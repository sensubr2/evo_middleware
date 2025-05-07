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
 * Description: BSD Sockets Interface (recv)
 *
 * Filename: trrecv.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:42  $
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

/*
 * Take some data from the receive queue and give it to the user 
 */
int recv(int socketDescriptor, char TM_FAR *bufferPtr, int bufferLength,
         int flags)
{
#define tcpVectPtr  ((ttTcpVectPtr)socketEntryPtr)

    ttSocketEntryPtr socketEntryPtr;
    ttPacketPtr      packetPtr;
    ttPacketPtr      nxtPacketPtr;
    ttPktLen         copyCount;
    ttPktLen         bufferLeftSpace;
    int              errorCode;
    tt8Bit           protocolNumber;
#ifdef TM_TMS320_C3_C5
    ttPktLen         bufferExtraSpace;
#endif /* TM_TMS320_C3_C5 */

    errorCode = TM_ENOERROR;
    copyCount = (ttPktLen)0;
/* PARAMETER CHECK */
/* Map from socket descriptor to locked socket entry pointer */
    socketEntryPtr = tfSocketCheckValidLock(socketDescriptor);
    if ( socketEntryPtr == TM_SOCKET_ENTRY_NULL_PTR )
    {
        errorCode = TM_EBADF;
        goto recvFinish;
    }
    if (    (bufferPtr == (char TM_FAR *)0)
/* we allow bufferlength between 0 and 65534 on 16-bit architecture */
         || (bufferLength == -1)
         || (bufferLength == 0)
         || ((flags & ~TM_RECV_FLAGS) != 0) )
    {
        errorCode = TM_EINVAL;
        goto recvFinish;
    }

    protocolNumber = socketEntryPtr->socProtocolNumber;
/* Check to see if the socket is connected */
    if (   (!(socketEntryPtr->socFlags & TM_SOCF_CONNECTED))
        && (protocolNumber != (tt8Bit)IP_PROTOTCP) )
    {
        errorCode = TM_ENOTCONN;
        goto recvFinish;
    }
/* If user did not set any wait/dontwait flag */
    if ((flags & TM_SOCF_MSG_WAIT_FLAGS) ==  0)
    {
/* use the socket default */
        flags |= (socketEntryPtr->socFlags & TM_SOCF_NONBLOCKING);
    }
    if (((flags & MSG_OOB) != 0) && (protocolNumber == (tt8Bit)IP_PROTOTCP))
    {
        errorCode = tfTcpRecvOobData((ttTcpVectPtr)socketEntryPtr, bufferPtr,
                                     flags);
        if (errorCode == TM_ENOERROR)
        {
            copyCount = (ttPktLen)1; /* one byte */
        }
        goto recvFinish;
    }
    packetPtr = socketEntryPtr->socReceiveQueueNextPtr;
/* Check for Data */
    if (packetPtr == TM_PACKET_NULL_PTR)
    {
        errorCode = socketEntryPtr->socRecvError;
        if (errorCode != TM_ENOERROR)
        {
            socketEntryPtr->socRecvError = 0;
            goto recvError;
        }
        if (protocolNumber == (tt8Bit)IP_PROTOTCP)
        {
/*
 * Check whether there is any reason to wait for more data. OK to make
 * a call to TCP state machine (instead of in-lining check on TCP state)
 * since there is no data in the receive queue anyway.
 */
            errorCode = tfTcpRecv((ttTcpVectPtr)socketEntryPtr);
            if (errorCode != TM_ENOERROR)
            {
                goto recvError;
            }
        }
        if (flags & TM_SOCF_NONBLOCKING)
        {
            errorCode = TM_EWOULDBLOCK;
            goto recvFinish;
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
            if (    (errorCode != TM_ENOERROR)
                 || (packetPtr == TM_PACKET_NULL_PTR) )
            {
                if (errorCode == TM_ENOERROR)
                {
                    if ( tm_16bit_one_bit_set(socketEntryPtr->socFlags,
                                              TM_SOCF_REOF) )
                    {
                        errorCode = TM_ESHUTDOWN;
                    }
                    else
                    {
                        errorCode = TM_EWOULDBLOCK;
                    }
                }
                goto recvError;
            }
#else /* TM_PEND_POST_NEEDED */
            socketEntryPtr->socRecvError = 0;
            goto recvError;
#endif /* TM_PEND_POST_NEEDED */
        }
    }
/* TCP socket */
    if (protocolNumber == (tt8Bit)IP_PROTOTCP)
    {
        if (tm_16bit_one_bit_set(tcpVectPtr->tcpsFlags, TM_TCPF_PACKET)
            && (packetPtr->pktLinkDataLength > (ttPktLen)bufferLength))
        {
/* bug ID 105: if TM_TCP_PACKET is set, check if the specified buffer size is
   smaller than the received TCP segment, in which case we return the error
   TM_EMSGSIZE. */
            errorCode = TM_EMSGSIZE;
            goto recvFinish;
        }

        if (    (socketEntryPtr->socOobMark != 0)
             && ((tt32Bit)bufferLength > socketEntryPtr->socOobMark) )
        {
/* stop reading at out of band mark, in case user cares about finding it */
            bufferLength = (int)(socketEntryPtr->socOobMark);
        }
        while (    (copyCount < (ttPktLen)bufferLength)
                && (packetPtr != TM_PACKET_NULL_PTR) )
        {
/* Copy the data */
        
            bufferLeftSpace = (ttPktLen)((ttPktLen)bufferLength - copyCount);
            if (packetPtr->pktLinkDataLength > bufferLeftSpace)
            {
/* 
 * There is more data in this packet than we have room for
 * So just copy and don't free up.
 */
#ifdef TM_TMS320_C3_C5

/* 
 * On a DSP platform, the amount of room left in the  buffer size must be 
 * even (i.e. divisible by 2 or 4, depending on the DSP word length) because 
 * it is not possible (currently) to track the byte offsets of individual 
 * links in a  packet. So if the space left in the buffer is not even, make
 * it so here.
 */
                bufferExtraSpace = (bufferLeftSpace & TM_DSP_ROUND_PTR);                
                if (bufferExtraSpace > 0)
                {
                    bufferLength    -= bufferExtraSpace;
                    bufferLeftSpace -= bufferExtraSpace;
                }
/* Check for socket option */
                if (socketEntryPtr->socOptions & SO_UNPACKEDDATA)
                {
                    tm_bcopy_to_unpacked(
                                  (ttConstVoidPtr) (packetPtr->pktLinkDataPtr),
                                  (ttVoidPtr) bufferPtr,
                                  (unsigned) (bufferLeftSpace));
                }
                else
#endif /* TM_TMS320_C3_C5 */
                {
                    tm_bcopy((ttConstVoidPtr)(packetPtr->pktLinkDataPtr),
                             (ttVoidPtr)bufferPtr,
                             (unsigned)(tm_packed_byte_count(bufferLeftSpace)));
                }

/* If the user is not peeking */
                if ((flags & MSG_PEEK) == 0)
                {
/* Update packet data pointer and length */
                    packetPtr->pktLinkDataPtr += 
                              tm_packed_byte_count(bufferLeftSpace);
                    packetPtr->pktLinkDataLength -= bufferLeftSpace;
                }
                copyCount = (ttPktLen)bufferLength;
            }
            else
            {
/* Copy this data area to the user buffer */
                copyCount += packetPtr->pktLinkDataLength;
#ifdef TM_TMS320_C3_C5
                if (socketEntryPtr->socOptions & SO_UNPACKEDDATA)
                {
                    tm_bcopy_to_unpacked(
                                  (ttConstVoidPtr) (packetPtr->pktLinkDataPtr),
                                  (ttVoidPtr) bufferPtr,
                                  (unsigned) (packetPtr->pktLinkDataLength));
/* Update the buffer Pointer */
                    bufferPtr += packetPtr->pktLinkDataLength;
                }
                else
#endif /* TM_TMS320_C3_C5 */
                {
                    tm_bcopy((ttConstVoidPtr)(packetPtr->pktLinkDataPtr),
                             (ttVoidPtr)bufferPtr,
                             (unsigned)(tm_packed_byte_count(
                                                packetPtr->pktLinkDataLength)));
/* Update the buffer Pointer */
                    bufferPtr += 
                            tm_packed_byte_count(packetPtr->pktLinkDataLength);
                }

                nxtPacketPtr = packetPtr->pktLinkNextPtr;

/* Since we copied the whole data area, free it if the user is not peeking */
                if ((flags & MSG_PEEK) == 0)
                {
                    tfFreeSharedBuffer(packetPtr, TM_SOCKET_LOCKED);
                }
/* 
 * For TCP, since there is no boundary, data is queued using
 * pktLinkNextPtr.
 */
                packetPtr = nxtPacketPtr;
            }
        }
/* If the user is not peeking */
        if ((flags & MSG_PEEK) == 0)
        {
/* Update receive queue */
            socketEntryPtr->socReceiveQueueNextPtr = packetPtr;
/*
 * Let TCP know that window is larger by copyCount. Update receive queue size.
 * Update out of band mark
 */
            tfTcpRecvCmplt((ttTcpVectPtr)socketEntryPtr, copyCount);
        }
    }
    else
    {
/* Datagram protocols */
        if (packetPtr->pktChainDataLength > (ttPktLen)bufferLength)
        {
            errorCode = TM_EMSGSIZE;
        }
        else
        {
            copyCount = packetPtr->pktChainDataLength;
/* If the user is not peeking */
            if ((flags & MSG_PEEK) == 0)
            {
/* Update receive queue */
                socketEntryPtr->socReceiveQueueNextPtr =
                                                   packetPtr->pktChainNextPtr;
/* Update receive queue size */
                socketEntryPtr->socRecvQueueBytes -= (tt32Bit)copyCount;
            }
            do
            {
/* Copy this data area to the user buffer */
#ifdef TM_TMS320_C3_C5
                if (socketEntryPtr->socOptions & SO_UNPACKEDDATA)
                {
                    tm_bcopy_to_unpacked(
                                  (ttConstVoidPtr) (packetPtr->pktLinkDataPtr),
                                  (ttVoidPtr) bufferPtr,
                                  (unsigned) (packetPtr->pktLinkDataLength));
                }
                else
#endif /* TM_TMS320_C3_C5 */
                {
                    tm_bcopy((ttConstVoidPtr)(packetPtr->pktLinkDataPtr),
                             (ttVoidPtr)bufferPtr,
                             (unsigned)(tm_packed_byte_count(
                                                packetPtr->pktLinkDataLength)));
                }
                nxtPacketPtr = packetPtr->pktLinkNextPtr;
/* Since we copied the whole data area, free it if the user is not peeking */
                if ((flags & MSG_PEEK) == 0)
                {
                    tfFreeSharedBuffer(packetPtr, TM_SOCKET_LOCKED);
                }
/* 
 * For Datagram protocols, Keep the datagram boundary
 */
                packetPtr = nxtPacketPtr;
            } while (packetPtr != TM_PACKET_NULL_PTR);
        }
    }

recvError:
    if (errorCode == TM_ESHUTDOWN)
    {
/* Clear end of file marker, if not peeking */
        if ( tm_16bit_one_bit_set(socketEntryPtr->socFlags, TM_SOCF_REOF) )
        {
            if (!(flags & MSG_PEEK))
            {
                socketEntryPtr->socFlags &= ~TM_SOCF_REOF;
            }
            errorCode = TM_ENOERROR;
        }
    }
recvFinish:
/*
 * If errorCode not set, will return copyCount, otherwise it will set
 * the errorCode in the user error array, and return TM_SOCKET_ERROR instead
 */
    return tfSocketReturn(socketEntryPtr, socketDescriptor,
                          errorCode, (int)copyCount);
#undef tcpVectPtr
}

