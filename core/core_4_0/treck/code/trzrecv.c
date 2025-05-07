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
 * Description: BSD Sockets Interface (tfZeroCopyRecv)
 *
 * Filename: trzrecv.c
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
 * Take some data from the receive queue and give it to the user 
 * Without a copy
 */
int tfZeroCopyRecv(int                   socketDescriptor, 
                   ttUserMessage TM_FAR *bufferHandlePtr, 
                   char TM_FAR * TM_FAR *dataPtrPtr,
                   int                   maxDataLength,
                   int                   flags)
{
#define tcpVectPtr  ((ttTcpVectPtr)socketEntryPtr)

    ttSocketEntryPtr socketEntryPtr;
    ttPacketPtr      packetPtr;
    ttPacketPtr      retPacketPtr;
    ttPktLen         copyCount;
    int              errorCode;
    tt8Bit           protocolNumber;
#if defined(TM_TMS320_C3_C5) && defined(TM_ERROR_CHECKING)
    ttPktLen         byteCount;
#endif /* TM_TMS320_C3_C5 && TM_ERROR_CHECKING */
#ifdef TM_TMS320_C3_C5
    ttPktLen         bcopyCount;
#endif /* TM_TMS320_C3 */


    errorCode = TM_ENOERROR;
    copyCount = (ttPktLen)0;
    retPacketPtr = TM_PACKET_NULL_PTR;
/* PARAMETER CHECK */
/* Map from socket descriptor to locked socket entry pointer */
    socketEntryPtr = tfSocketCheckValidLock(socketDescriptor);
    if ( socketEntryPtr == TM_SOCKET_ENTRY_NULL_PTR )
    {
        errorCode = TM_EBADF;
        goto zeroCopyRecvFinish;
    }
    if (    (bufferHandlePtr == (ttUserMessage TM_FAR *)0)
         || (dataPtrPtr == (char TM_FAR * TM_FAR *)0)
/* we allow bufferlength between 0 and 65534 on 16-bit architecture */
         || (maxDataLength == -1)
         || (maxDataLength == 0)
         || ((flags & ~TM_ZEROCOPYRECV_FLAGS) != 0) )
    {
        errorCode = TM_EINVAL;
        goto zeroCopyRecvFinish;
    }
    protocolNumber = socketEntryPtr->socProtocolNumber;
/* Check to see if the socket is connected */
    if (    (!(socketEntryPtr->socFlags & TM_SOCF_CONNECTED))
         && (protocolNumber != (tt8Bit)IP_PROTOTCP) )
    {
        errorCode = TM_ENOTCONN;
        goto zeroCopyRecvFinish;
    }
/* If user did not set any wait/dontwait flag */
    if ((flags & TM_SOCF_MSG_WAIT_FLAGS) ==  0)
    {
/* use the socket default */
        flags |= (socketEntryPtr->socFlags & TM_SOCF_NONBLOCKING);
    }
    packetPtr = socketEntryPtr->socReceiveQueueNextPtr;
/* Check for Data */
    if (packetPtr == TM_PACKET_NULL_PTR)
    {
        errorCode = socketEntryPtr->socRecvError;
        if (errorCode != TM_ENOERROR)
        {
            socketEntryPtr->socRecvError = 0;
            goto zeroCopyRecvError;
        }
        if (protocolNumber == IP_PROTOTCP)
        {
/*
 * Check whether there is any reason to wait for more data. OK to make
 * a call to TCP state machine (instead of in-lining check on TCP state)
 * since there is no data in the receive queue anyway.
 */
            errorCode = tfTcpRecv((ttTcpVectPtr)socketEntryPtr);
            if (errorCode != TM_ENOERROR)
            {
                goto zeroCopyRecvError;
            }
        }
        if (flags & TM_SOCF_NONBLOCKING)
        {
            errorCode = TM_EWOULDBLOCK;
            goto zeroCopyRecvFinish;
        }
        else
        {
#ifdef TM_PEND_POST_NEEDED
            errorCode = tm_pend(&socketEntryPtr->socRecvPendEntry,
                                &socketEntryPtr->socLockEntry);
            if (errorCode != TM_ENOERROR)
            {
                socketEntryPtr->socRecvError = 0;
            }
            packetPtr = socketEntryPtr->socReceiveQueueNextPtr;
            if ((errorCode != TM_ENOERROR) || (packetPtr==TM_PACKET_NULL_PTR))
            {
                if (errorCode == TM_ENOERROR)
                {
                    errorCode = TM_EWOULDBLOCK;
                }
                goto zeroCopyRecvError;
            }
#else /* TM_PEND_POST_NEEDED */
            socketEntryPtr->socRecvError = 0;
            goto zeroCopyRecvError;
#endif /* TM_PEND_POST_NEEDED */
        }
    }
/* TCP socket */
    if (protocolNumber==IP_PROTOTCP)
    {
        if (tm_16bit_one_bit_set(tcpVectPtr->tcpsFlags, TM_TCPF_PACKET)
            && (packetPtr->pktLinkDataLength > (ttPktLen)maxDataLength))
        {
/* bug ID 105: if TM_TCP_PACKET is set, check if the specified buffer size is
   smaller than the received TCP segment, in which case we return the error
   TM_EMSGSIZE. */
            errorCode = TM_EMSGSIZE;
            goto zeroCopyRecvFinish;
        }

        if (    (socketEntryPtr->socOobMark != 0)
             && ((flags & MSG_PEEK) == 0)
             && ((tt32Bit)maxDataLength > socketEntryPtr->socOobMark) )
        {
/* stop reading at out of band mark, in case user cares about finding it */
            maxDataLength = (int)(socketEntryPtr->socOobMark);
        }
/* duplicate or hand over the data */
        if (packetPtr->pktLinkDataLength > (ttPktLen)maxDataLength)
        {
/* If the user is not peeking */
            if ((flags & MSG_PEEK) == 0)
            {
/* 
 * There is more data in this packet than we have room for
 * So just duplicate packet  and don't free up update the packet pointer
 */
                retPacketPtr = tfDuplicateSharedBuffer(packetPtr);
                if (retPacketPtr == TM_PACKET_NULL_PTR)
                {
                    errorCode = TM_ENOBUFS;
                    goto zeroCopyRecvFinish;
                }
                else
                {
/*
 * Update receive queue internal pointer to get passed the user received
 * data
 */
                    packetPtr->pktLinkDataPtr += 
                              tm_packed_byte_count((ttPktLen)maxDataLength);
                    packetPtr->pktLinkDataLength -= (ttPktLen)maxDataLength;
                    copyCount = (ttPktLen)maxDataLength;
                }
            }
/* If the user is peeking. */
            else
            {
/* 
 * There is more data in this packet than the user wants. Let him have
 * a peek at it, up to his maximum data length.
 */
                retPacketPtr = packetPtr;
                copyCount = (ttPktLen)maxDataLength;
            }
        }
/* 
 * If user has more than enough room for our packet:
 */
        else
        {
            retPacketPtr = packetPtr;
/* If the user is not peeking */
            if ((flags & MSG_PEEK) == 0)
            {
/* 
 * Remove the packet from the receive queue, user owns the packet.
 * For TCP, since there is no boundary, data is queued using
 * pktLinkNextPtr.
 */
                socketEntryPtr->socReceiveQueueNextPtr =
                                                   packetPtr->pktLinkNextPtr;
/* Need to set pktLinkNextPtr to null for tfFreeZeroCopyBuffer() */
                packetPtr->pktLinkNextPtr = TM_PACKET_NULL_PTR;
            }
            copyCount = retPacketPtr->pktLinkDataLength;
        }
/* If the user is not peeking */
        if ((flags & MSG_PEEK) == 0)
        {
/* User owns the packet and is allowed to free it */
            retPacketPtr->pktUserFlags = TM_PKTF_USER_OWNS;
/*
 * Let TCP know that window is larger by copyCount. Update receive queue size.
 * Update out of band mark
 */
            tfTcpRecvCmplt((ttTcpVectPtr)socketEntryPtr, copyCount);
        }
    }
    else
    {
        if (packetPtr->pktChainDataLength > (ttPktLen)maxDataLength)
        {
            errorCode = TM_EMSGSIZE;
        }
        else
        {
            copyCount = packetPtr->pktChainDataLength;
/* Check for IP Fragmented data */
            if (    (    packetPtr->pktLinkDataLength 
                      != packetPtr->pktChainDataLength )
                 && (    (flags & MSG_SCATTERED) == 0 )
#ifdef TM_TMS320_C3_C5
/* Make sure we do not copy twice for DSP */
                 && ( !(socketEntryPtr->socOptions & SO_UNPACKEDDATA) )
#endif /* TM_TMS320_C3_C5 */
               )
            {
/*
 * Because the incoming data is fragmented and we need to deliver the whole
 * datagram back to the user (to preserve datagram boundaries), because
 * the user does not want scattered data, and we are not going to copy the
 * data anyways at the end of this routine for DSP, we are forced to copy to 
 * make the data contiguous. 
 */
                retPacketPtr = tfGetSharedBuffer(
                                               TM_MAX_SEND_HEADERS_SIZE,
                                               packetPtr->pktChainDataLength,
                                               TM_16BIT_ZERO);
                if (retPacketPtr == TM_PACKET_NULL_PTR)
                {
                    errorCode = TM_ENOBUFS;
                    goto zeroCopyRecvFinish;
                }
                else
                {
/* If the user is not peeking */
                    if ((flags & MSG_PEEK) == 0)
                    {
/* Remove the fragmented piece from the receive queue */
                        socketEntryPtr->socReceiveQueueNextPtr=
                                                   packetPtr->pktChainNextPtr;
/* Update receive queue size */
                        socketEntryPtr->socRecvQueueBytes -=
                                                           (tt32Bit)copyCount;
/* User owns the packet and is allowed to free it */
                        retPacketPtr->pktUserFlags = TM_PKTF_USER_OWNS;
                    }
                    else
                    {
/*
 * Link in the new allocated non fragmented shared buffer in the receive
 * queue, and remove the fragmented piece.
 */
                        retPacketPtr->pktChainNextPtr =
                                                   packetPtr->pktChainNextPtr;
                        socketEntryPtr->socReceiveQueueNextPtr = retPacketPtr;
                    }
                    tfCopyPacket(packetPtr, retPacketPtr);
/* Since we copied the whole data area, free it */
                    tfFreePacket(packetPtr, TM_SOCKET_LOCKED);
                }
            }
            else
            {
/*
 * If the packet is NOT IP fragmented, or the user wants scattered data,
 * or we know we are going to copy the packet anyways at the end of 
 * this routine to unpack DSP data, then we just hand the scattered packet 
 */
                retPacketPtr = packetPtr;
/* If the user is not peeking */
                if ((flags & MSG_PEEK) == 0)
                {
/* Remove the packet from the receive queue */
                    socketEntryPtr->socReceiveQueueNextPtr=
                                                   packetPtr->pktChainNextPtr;
/* Update the receive queue size */
                    socketEntryPtr->socRecvQueueBytes -= (tt32Bit)copyCount;
/* User owns the packet and is allowed to free it */
                    retPacketPtr->pktUserFlags = TM_PKTF_USER_OWNS;
                }
            }
        }
    }

zeroCopyRecvError:
    if (errorCode == TM_ESHUTDOWN)
    {
/* Clear end of file marker, if not peeking */
        if ( tm_16bit_one_bit_set(socketEntryPtr->socFlags, TM_SOCF_REOF) )
        {
            if (!(flags & MSG_PEEK))
            {
                socketEntryPtr->socFlags &= ~TM_SOCF_REOF;
            }
            errorCode = TM_SOCF_REOF;
        }
    }

zeroCopyRecvFinish:
    if (errorCode != TM_ENOERROR) /* Error or EOF */
    {
        if (errorCode == TM_SOCF_REOF)
        {
/* Do not set error, so zero copyCount will be returned by tfSocketReturn() */
            errorCode = TM_ENOERROR;
        }
        if ( bufferHandlePtr != (ttUserMessage TM_FAR *)0)
        {
            *bufferHandlePtr = TM_PACKET_NULL_PTR;
        }
    }
    else /* no error */
    {
#ifdef TM_TMS320_C3_C5
        if (socketEntryPtr->socOptions & SO_UNPACKEDDATA)
        {            
            *bufferHandlePtr = tfGetZeroCopyBuffer( copyCount, 
                                                    dataPtrPtr);

            if (*bufferHandlePtr == (ttUserMessage) 0)
            {
                errorCode = TM_ENOBUFS;                
            }
            else
            {
                packetPtr = retPacketPtr;
/* 
 * Note: Enable the code inside TM_ERROR_CHECKING, and remove the
 * tfKernelError statement, when we do support TCP scattered recv.
 */
#ifdef TM_ERROR_CHECKING
                byteCount = copyCount;
#endif /* TM_ERROR_CHECKING */
                do
                {
#ifdef TM_ERROR_CHECKING
                    if (byteCount >= packetPtr->pktLinkDataLength)
                    {
                        byteCount -= packetPtr->pktLinkDataLength;
                        bcopyCount = packetPtr->pktLinkDataLength;
                    }
                    else
                    {
                        tfKernelError("tfZeroCopyRecv", 
          "Scattered TCP zero copy recv, or corrupted UDP zero copy recv");
                        bcopyCount = byteCount;
                        byteCount = 0;
                    }
#else /* !TM_ERROR_CHECKING */
                    bcopyCount = packetPtr->pktLinkDataLength;
#endif /* TM_ERROR_CHECKING */
                    tm_bcopy_to_unpacked( packetPtr->pktLinkDataPtr,
                                          *dataPtrPtr,
                                          bcopyCount );
                    packetPtr = packetPtr->pktLinkNextPtr;
                }
                while (    (packetPtr != (ttPacketPtr)0) 
#ifdef TM_ERROR_CHECKING
                        && (byteCount != (ttPktLen)0)
#endif /* TM_ERROR_CHECKING */
                    );
            }

            tfFreePacket(retPacketPtr, TM_SOCKET_LOCKED);
        }
        else
#endif /* TM_TMS320_C3_C5 */
        {
#ifdef TM_LINT
LINT_NULL_PTR_BEGIN(bufferHandlePtr)
LINT_NULL_PTR_BEGIN(retPacketPtr)
LINT_NULL_PTR_BEGIN(dataPtrPtr)
#endif/* TM_LINT */
/* Return buffer handle to the user */
            *bufferHandlePtr = (ttUserMessage)retPacketPtr;
/* Return data pointer to the user */
            *dataPtrPtr = (char TM_FAR *)retPacketPtr->pktLinkDataPtr;
#ifdef TM_LINT
LINT_NULL_PTR_END(bufferHandlePtr)
LINT_NULL_PTR_END(retPacketPtr)
LINT_NULL_PTR_END(dataPtrPtr)
#endif/* TM_LINT */
        }
    }
/*
 * Return read bytes to the user:
 * If errorCode not set, will return copyCount, otherwise it will set
 * the errorCode in the user error array, and return TM_SOCKET_ERROR instead
 */
    return tfSocketReturn(socketEntryPtr, socketDescriptor,
                          errorCode, (int)copyCount);
#undef tcpVectPtr
}
