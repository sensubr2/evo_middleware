/*
 * Copyright Notice:
 * Copyright Elmic Systems Japan 1997, 1998
 * Copyright Treck Incorporated 1997, 1998
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Treck Incorporated OR
 * Elmic Systems.  Copyright laws and International Treaties protect the 
 * contents of this file.  Unauthorized use is prohibited.  All rights 
 * reserved.
 *
 * Description: BSD Sockets Interface (send)
 *
 * Filename: trsend.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:34  $
 * Author:
 * Version:  $Revision:   1.4  $
 * Description:
 *
*  Project Name        : Core 3.5
*  Task/Module Name    : Treck IP stack
*  File Name           : trsend.c
*  Author              : Ian Walker
*  Originated          : 25th September 2001
*
*  Description         : BSD Sockets Interface (send)

*                        
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  $Revision:   1.4  $$Author:   SAMWAYJ  $$Date:   Sep 19 2002 16:03:34  $
*
******************************************************************************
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

/*
 * Append small packets to the end of a previous buffers. Used
 * only by TCP send.
 */
static ttPktLen tfSendAppend(ttSocketEntryPtr socketEntryPtr,
                             char     TM_FAR *bufferPtr,
                             ttPktLen         bufferLength);

/* 
 * Send some data on the network
 * For datagram protocol make sure there is enough room
 * for the whole datagram, for stream protocol send a piece
 */
int tr_send (int socketDescriptor, char TM_FAR *bufferPtr, int bufferLength,
          int flags)
{
    ttSocketEntryPtr socketEntryPtr;
    ttTcpVectPtr     tcpVectPtr;
    int              errorCode;
    int              hdrSize;
    tt32Bit          maxQueueSize;
    ttPktLen         copyBytes;
    ttPktLen         appendBytes;
    tt32Bit          amountToCopy;
    ttPacketPtr      newPacketPtr;
    tt8Bit           protocol;
    
    errorCode = TM_ENOERROR;
    protocol = TM_8BIT_ZERO;
    copyBytes = (ttPktLen)0;

/* Map from socket descriptor to locked socket entry pointer */
    socketEntryPtr = tfSocketCheckValidLock(socketDescriptor);
    if ( socketEntryPtr == TM_SOCKET_ENTRY_NULL_PTR )
    {
        errorCode = TM_EBADF;
        goto sendFinish;
    }
    tcpVectPtr = (ttTcpVectPtr)socketEntryPtr;
    if (    (bufferPtr == (char TM_FAR *)0)
/* we allow bufferlength between 0 and 65534 on 16-bit architecture */
         || (bufferLength == -1)
         || (bufferLength == 0)
         || ((flags & ~TM_SEND_FLAGS) != 0) )
    {
        errorCode = TM_EINVAL;
        goto sendFinish;
    }
    
    errorCode = socketEntryPtr->socSendError;
    if (errorCode != TM_ENOERROR)
    {
        socketEntryPtr->socSendError = 0;
        goto sendFinish;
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
    protocol = socketEntryPtr->socProtocolNumber;
    if (protocol == (tt8Bit)IP_PROTOTCP)
    {
        hdrSize = 0;
        if (tm_16bit_one_bit_set(tcpVectPtr->tcpsFlags, TM_TCPF_PACKET))
        {
            if (bufferLength > tcpVectPtr->tcpsEffSndMss)
            {
/* bug ID 105: if TM_TCP_PACKET is set, check if the specified buffer size is
   larger than the effective MSS, in which case we return the error
   TM_EMSGSIZE. */
                errorCode = TM_EMSGSIZE;
                goto sendFinish;
            }
/* So that we have room to copy the header */
            hdrSize = TM_MAX_SEND_TCP_HEADERS_SIZE;
/* So that we send like UDP, preserving datagram boundaries */
            protocol = IP_PROTOTPACKET; 
        }

        if (tm_16bit_one_bit_set( socketEntryPtr->socFlags,
                                  TM_SOCF_NO_MORE_SEND_DATA))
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
            goto sendFinish;
        }
        else
        {
/* ANVL 5.24 + 5.25: Queue data in SYN-SENT, and SYN-RCVD states */
            if (tcpVectPtr->tcpsState < TM_TCPS_SYN_SENT)
            {
/* If no connection establishment has started */
                errorCode = TM_ENOTCONN;
                goto sendFinish;
            }
        }
    }
    else
    {
/* Non TCP sockets */
        if (!(socketEntryPtr->socFlags & TM_SOCF_CONNECTED))
        {
            errorCode = TM_ENOTCONN;
            goto sendFinish;
        }
        hdrSize = TM_MAX_SEND_HEADERS_SIZE;
    }
    if ( (    socketEntryPtr->socSendQueueBytes + (tt32Bit)bufferLength
           <= maxQueueSize ) )
    {
/* Allocate the packet/data */
        if (protocol == (tt8Bit)IP_PROTOTCP)
        {
            if (    ( socketEntryPtr->socSendQueueBytes != 0 )
                 && (    (unsigned)bufferLength
                      <= (unsigned)socketEntryPtr->socSendAppendThreshold )
                 && ( (flags & MSG_OOB) == 0 ) )
            {
                copyBytes = tfSendAppend( socketEntryPtr,
                                          bufferPtr,
                                          (ttPktLen)bufferLength );
                if (copyBytes != (ttPktLen)0)
                {
                    goto sendFinish; /* All bytes appended. We are done */
                }
/* No byte appended. We will allocate new buffer for bufferLength */
            }
        }
        newPacketPtr = tfGetSharedBuffer(hdrSize,
                                         (ttPktLen)bufferLength,
                                         TM_16BIT_ZERO);
        if (newPacketPtr == TM_PACKET_NULL_PTR)
        {
/*
 * Only return an error if copyBytes is 0 to let the user know some
 * data has been copied
 */
            errorCode = TM_ENOBUFS;
        }
        else
        {
/* Copy the data */

#ifdef TM_TMS320_C3_C5
            if (socketEntryPtr->socOptions & SO_UNPACKEDDATA)
            {
                tm_bcopy_to_packed((ttConstVoidPtr) bufferPtr,
                    (ttVoidPtr)(newPacketPtr->pktLinkDataPtr),
                    (unsigned)bufferLength);
            }
            else
#endif /* TM_TMS320_C3_C5 */
            {
                tm_bcopy((ttConstVoidPtr)bufferPtr,
                         (ttVoidPtr)(newPacketPtr->pktLinkDataPtr),
                         (unsigned) tm_packed_byte_count(bufferLength) );
            }

/* Send the data */
            errorCode = tfSocketSend(socketEntryPtr,
                                     newPacketPtr,(unsigned)bufferLength,
                                     flags);
            if (errorCode == TM_ENOERROR)
            {
                copyBytes += (ttPktLen)bufferLength;
            }
            goto sendFinish;
        }
    }
    else
    {   
        if (flags & TM_SOCF_NONBLOCKING)
        {
            if (protocol == IP_PROTOTCP)
            {
/*
 * For TCP only: Handle situation, not enough room in the send queue 
 * for the message in NONBLOCKING MODE
 */
/* Calculate the amount to copy */
                amountToCopy =   maxQueueSize
                               - socketEntryPtr->socSendQueueBytes;
/* Dont queue up anything if less than 1/4 of the send queue is available */
                if (amountToCopy < socketEntryPtr->socLowSendQueueBytes)
                {
/* "Silly Queueing Avoidance" of TCP packets */
                    errorCode = TM_EWOULDBLOCK;
                    goto sendFinish;
                }
                if (    ( socketEntryPtr->socSendQueueBytes != 0 )
                     && (    (ttPktLen)amountToCopy
                          <= (ttPktLen)socketEntryPtr->socSendAppendThreshold)
                     && ( (flags & MSG_OOB) == 0 ) )
                {
                    copyBytes = tfSendAppend( socketEntryPtr,
                                              bufferPtr,
                                              (ttPktLen)amountToCopy );
                    if (copyBytes != (ttPktLen)0)
                    {
                        goto sendFinish; /* All bytes appended. We are done */
                    }
/* No byte appended. We will allocate new buffer */
                }
/* Allocate the packet/data */
                newPacketPtr = tfGetSharedBuffer(hdrSize,
                                                 (ttPktLen)amountToCopy,
                                                 TM_16BIT_ZERO);
                if (newPacketPtr == TM_PACKET_NULL_PTR)
                {
/*
 * Only return an error if copyBytes is 0 to let the user know some
 * data has been copied
 */
                    errorCode = TM_ENOBUFS;
                    goto sendFinish;
                }
/* Copy the portion of the data that fits in the send queue */
#ifdef TM_TMS320_C3_C5
                if (socketEntryPtr->socOptions & SO_UNPACKEDDATA)
                {
                    tm_bcopy_to_packed(
                                (ttConstVoidPtr) bufferPtr,
                         (ttVoidPtr)(newPacketPtr->pktLinkDataPtr),
                         (unsigned)amountToCopy);
                }
                else
#endif /* TM_TMS320_C3_C5 */
                {
                    tm_bcopy((ttConstVoidPtr)bufferPtr,
                             (ttVoidPtr)(newPacketPtr->pktLinkDataPtr),
                             (unsigned) tm_packed_byte_count(amountToCopy));
                }
/* Send a portion of the data */
                errorCode = tfSocketSend(socketEntryPtr,newPacketPtr,
                                         (ttPktLen)amountToCopy, flags);
                copyBytes = (ttPktLen)amountToCopy;
            }
            else
            {

                if ((tt32Bit)bufferLength >
                                         socketEntryPtr->socMaxSendQueueBytes)
                {
                    errorCode = TM_EMSGSIZE;
                    goto sendFinish;
                }
                else
                {
                    errorCode = TM_EWOULDBLOCK;
                    goto sendFinish;
                }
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
/* "Silly Queueing Avoidance" of TCP packets */
                    while (   (amountToCopy < socketEntryPtr->
                                                    socLowSendQueueBytes)
                           && ((amountToCopy + (tt32Bit)copyBytes) <
                                                    (tt32Bit)bufferLength) )

                    {
/*
 * Delay until we have at least 1/4 of send queue free or we have room
 * for all of our remaining data
 */
                        errorCode = tm_pend(
                                    &socketEntryPtr->socSendPendEntry,
                                    &socketEntryPtr->socLockEntry);
#ifdef TM_PEND_POST_NEEDED
                        if (errorCode != TM_ENOERROR)
                        {
/* TCP hard error occured. Let the user know about it */
                            socketEntryPtr->socSendError = 0;
                            goto sendFinish;
                        }
/* recompute amount of data left in the send queue after the pend */
                        amountToCopy =   maxQueueSize
                                       - socketEntryPtr->socSendQueueBytes;
#else /* TM_PEND_POST_NEEDED */
                        socketEntryPtr->socSendError = 0;
                        goto sendFinish;
#endif /* TM_PEND_POST_NEEDED */
                    }
/* Do not copy more than bufferlength */
                    if (   (amountToCopy + (tt32Bit)copyBytes)
                         > (tt32Bit)bufferLength )
                    {
                        amountToCopy =   (tt32Bit)bufferLength
                                       - (tt32Bit)copyBytes;
                    }
/*
 * If amount to copy is less than the append threshold and there is a
 * packet in the send queue, and we are not sending out of band data
 */
                    if (    ( socketEntryPtr->socSendQueueBytes != 0 )
                         && ((ttPktLen)amountToCopy <=
                             (ttPktLen)socketEntryPtr->socSendAppendThreshold)
                         && ( (flags & MSG_OOB) == 0 ) )
                    {
                        appendBytes = tfSendAppend( socketEntryPtr,
                                                    bufferPtr,
                                                    (ttPktLen)amountToCopy );
                        if (appendBytes != (ttPktLen)0)
                        {
/* Appended the whole buffer */
                            copyBytes += appendBytes;
#ifdef TM_TMS320_C3_C5
                            if (socketEntryPtr->socOptions & SO_UNPACKEDDATA)
                            {
                                 bufferPtr += (unsigned int)appendBytes;
                            }
                            else
#endif /* TM_TMS320_C3_C5 */
                            {
                                 bufferPtr += (unsigned int)
                                           tm_packed_byte_count(appendBytes);
                            }
                            continue;
                        }
/* Could not append the user data, allocate a new buffer below */
                    }
/* Allocate the packet/data */
                    newPacketPtr = tfGetSharedBuffer(hdrSize,
                                                     (ttPktLen)amountToCopy,
                                                     TM_16BIT_ZERO);
                    if (newPacketPtr == TM_PACKET_NULL_PTR)
                    {
/*
 * Only return an error if copyBytes is 0 to let the user know some
 * data has been copied
 */
                        if (copyBytes == (ttPktLen)0)
                        {
                            errorCode = TM_ENOBUFS;
                        }
                        goto sendFinish;
                    }
/* Copy the data */
#ifdef TM_TMS320_C3_C5
                    if (socketEntryPtr->socOptions & SO_UNPACKEDDATA)
                    {
                        tm_bcopy_to_packed(
                                    (ttConstVoidPtr) bufferPtr,
                             (ttVoidPtr)(newPacketPtr->pktLinkDataPtr),
                             (unsigned)amountToCopy);
                        bufferPtr += (ttPktLen)amountToCopy;
                    }
                    else
#endif /* TM_TMS320_C3_C5 */
                    {
                        tm_bcopy((ttConstVoidPtr)bufferPtr,
                                 (ttVoidPtr)(newPacketPtr->pktLinkDataPtr),
                                 (unsigned) tm_packed_byte_count(amountToCopy));
                        bufferPtr += 
                                (ttPktLen)tm_packed_byte_count(amountToCopy);
                    }
/* send up to the max send queue size */
                    errorCode = tfSocketSend(socketEntryPtr,
                                             newPacketPtr,
                                             (ttPktLen)amountToCopy,
                                             flags);
                    if (errorCode != TM_ENOERROR)
                    {
                        goto sendFinish;
                    }
                    copyBytes += (ttPktLen)amountToCopy;
                } while (    (copyBytes < (ttPktLen)bufferLength)
                          && (tm_16bit_bits_not_set(
                                        socketEntryPtr->socFlags,
                                        TM_SOCF_NO_MORE_SEND_DATA)) );
            }
            else
            {
                if ((tt32Bit)bufferLength >
                                         socketEntryPtr->socMaxSendQueueBytes)
                {
                    errorCode = TM_EMSGSIZE;
                    goto sendFinish;
                }
/* loop until we have enough room for the entire datagram */
#ifdef TM_PEND_POST_NEEDED
                do
                {
                    errorCode = tm_pend(&socketEntryPtr->socSendPendEntry,
                                        &socketEntryPtr->socLockEntry);
                    if (errorCode != TM_ENOERROR)
                    {
                        socketEntryPtr->socSendError = 0;
                        goto sendFinish;
                    }
                } while(socketEntryPtr->socSendQueueBytes
                        + (tt32Bit)bufferLength >
                                        socketEntryPtr->socMaxSendQueueBytes);
                newPacketPtr = tfGetSharedBuffer(hdrSize,
                                                 (ttPktLen)bufferLength,
                                                 TM_16BIT_ZERO);
                if (newPacketPtr == TM_PACKET_NULL_PTR)
                {
                    errorCode = TM_ENOBUFS;
                    goto sendFinish;
                }
/* Copy the data */
#ifdef TM_TMS320_C3_C5
                if (socketEntryPtr->socOptions & SO_UNPACKEDDATA)
                {
                    tm_bcopy_to_packed(
                                 (ttConstVoidPtr) bufferPtr,
                        (ttVoidPtr)(newPacketPtr->pktLinkDataPtr),
                        (unsigned)bufferLength);
                }
                else
#endif /* TM_TMS320_C3_C5 */
                {
                    tm_bcopy((ttConstVoidPtr)bufferPtr,
                            (ttVoidPtr)(newPacketPtr->pktLinkDataPtr),
                            (unsigned)tm_packed_byte_count(bufferLength) );
                }

/* Send all of the data */
                errorCode = tfSocketSend(socketEntryPtr,newPacketPtr,
                                         (ttPktLen)bufferLength,flags);
                copyBytes = (ttPktLen)bufferLength;
#else /* TM_PEND_POST_NEEDED */
                socketEntryPtr->socSendError = 0;
                goto sendFinish;
#endif /* TM_PEND_POST_NEEDED */
            }
        }
    }

sendFinish:
    if (    (flags & MSG_EOF)
        && (errorCode == TM_ENOERROR)
        && (   (protocol == IP_PROTOTCP)
            || (protocol == IP_PROTOTPACKET) )
        && ((int)copyBytes == bufferLength) )
    {
/* TCP close */
        errorCode = tfTcpClose((ttTcpVectPtr)socketEntryPtr);
    }
/*
 * If errorCode not set, will return copyBytes, otherwise it will set
 * the errorCode in the user error array, and return TM_SOCKET_ERROR instead
 */
    return tfSocketReturn(socketEntryPtr, socketDescriptor,
                          errorCode, (int)copyBytes);
}

/*
 * Try and append the user buffer to the end of the last packet
 * in the TCP send queue. Copy all or nothing, i.e., if there is not
 * enough room for all the user data, do not append anything.
 */
#ifdef TM_LINT
LINT_NULL_PTR_BEGIN(prevPacketPtr)
#endif/* TM_LINT */
static ttPktLen tfSendAppend ( ttSocketEntryPtr  socketEntryPtr,
                               char TM_FAR       *bufferPtr,
                               ttPktLen          bufferLength )
{
    ttPacketPtr     prevPacketPtr;
    ttPktLen        leftOverBytes;
    ttSharedDataPtr pktShrDataPtr;
#ifdef TM_TMS320_C3_C5
    unsigned int    destOffset;
#endif /* TM_TMS320_C3_C5 */

    prevPacketPtr = socketEntryPtr->socSendQueueLastPtr;
#ifdef TM_ERROR_CHECKING
    if (prevPacketPtr == TM_PACKET_NULL_PTR)
    {
        tfKernelError("tfSendAppend", "Send queue corrupted");
    }
#endif /* TM_ERROR_CHECKING */
    pktShrDataPtr = prevPacketPtr->pktSharedDataPtr;
    leftOverBytes = (ttPktLen)
           (   tm_byte_count(   pktShrDataPtr->dataBufLastPtr 
                              - prevPacketPtr->pktLinkDataPtr )
             - prevPacketPtr->pktLinkDataLength );
    if (bufferLength > leftOverBytes)
    {
        bufferLength = 0;
    }
    if (bufferLength != 0)
    {
#ifdef TM_TMS320_C3_C5
        destOffset = prevPacketPtr->pktLinkDataLength % TM_DSP_BYTES_PER_WORD;
        if (socketEntryPtr->socOptions & SO_UNPACKEDDATA)
        {
/* DSP: copies unpacked data from the user into packed data, appending it to the
   end of the last packet in the send queue */
            tm_bcopy_to_packed_offset(
                    (ttConstVoidPtr) bufferPtr,
                    prevPacketPtr->pktLinkDataPtr 
                      + tm_packed_byte_count(prevPacketPtr->pktLinkDataLength),
                    (unsigned)bufferLength,
                    destOffset);
        }
        else if (destOffset != 0)
        {
/* DSP: copies packed data from the user, appending it to the end of the last
   packet in the send queue.  Can't use bcopy since the last buffer isn't
   aligned (not a multiple of the word size). */
            tfMemCopyOffset( (int *) bufferPtr, 0,
                             (int *) (prevPacketPtr->pktLinkDataPtr
                               + tm_packed_byte_count(
                                   prevPacketPtr->pktLinkDataLength)),
                             destOffset,
                             bufferLength );
        }
        else
#endif /* TM_TMS320_C3_C5 */
        {
            tm_bcopy( bufferPtr,
                        prevPacketPtr->pktLinkDataPtr 
                      + tm_packed_byte_count(prevPacketPtr->pktLinkDataLength),
                      (unsigned) tm_packed_byte_count(bufferLength) );
        }
        
        prevPacketPtr->pktLinkDataLength += bufferLength;
        socketEntryPtr->socSendQueueBytes += (tt32Bit)bufferLength;
        (void)tfTcpSendPacket((ttTcpVectPtr)socketEntryPtr);
    }
    return bufferLength; /* amount appended */
}
#ifdef TM_LINT
LINT_NULL_PTR_END(prevPacketPtr)
#endif/* TM_LINT */

