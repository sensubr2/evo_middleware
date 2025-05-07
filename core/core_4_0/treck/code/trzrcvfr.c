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
 * Description: BSD Sockets Interface (tfZeroCopyRecvFrom)
 *
 * Filename: trzrcvfr.c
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
 */
int tfZeroCopyRecvFrom(int                     socketDescriptor, 
                       ttUserMessage   TM_FAR *bufferHandlePtr, 
                       char   TM_FAR * TM_FAR *dataPtrPtr,
                       int                     maxDataLength,
                       int                     flags, 
                       struct sockaddr TM_FAR *fromAddressPtr,
                       int             TM_FAR *fromAddressLengthPtr)
{
    ttSocketEntryPtr    socketEntryPtr;
    ttPacketPtr         packetPtr;
    ttPacketPtr         retPacketPtr;
    ttPktLen            copyCount;
    int                 errorCode;
    ttSockAddrPtrUnion  tempSockAddr;
#if (defined(TM_ERROR_CHECKING) && defined(TM_TMS320_C3_C5))
    ttPktLen            byteCount;
#endif /* TM_ERROR_CHECKING && TM_TMS320_C3_C5 */
#ifdef TM_TMS320_C3_C5
    ttPktLen            bcopyCount;
#endif /* TM_TMS320_C3_C5 */
    
    tempSockAddr.sockPtr = fromAddressPtr;
    errorCode = TM_ENOERROR;
    copyCount = (ttPktLen)0;
    retPacketPtr = TM_PACKET_NULL_PTR;
/* PARAMETER CHECK */
/* Map from socket descriptor to locked socket entry pointer */
    socketEntryPtr = tfSocketCheckValidLock(socketDescriptor);
    if ( socketEntryPtr == TM_SOCKET_ENTRY_NULL_PTR )
    {
        errorCode = TM_EBADF;
        goto zeroCopyRecvFromFinish;
    }
    if (    (bufferHandlePtr == (ttUserMessage TM_FAR *)0)
         || (dataPtrPtr == (char TM_FAR * TM_FAR *)0)
/* we allow bufferlength between 0 and 65534 on 16-bit architecture */
         || (maxDataLength == -1)
         || (maxDataLength == 0)
         || ((flags & ~TM_ZEROCOPYRECVFROM_FLAGS) != 0)
/* If user requested the address */
         || (    (fromAddressPtr != TM_SOCKADDR_NULL_PTR)
/*  and no room for the address */
              && (   (fromAddressLengthPtr == (int TM_FAR *)0)
                  || ((unsigned)*fromAddressLengthPtr < sizeof(struct sockaddr_in)) ) ) )
    {
        errorCode = TM_EINVAL;
        goto zeroCopyRecvFromFinish;
    }
    
/*Check to see if it is a TCP socket */
    if (socketEntryPtr->socProtocolNumber == IP_PROTOTCP)
    {
        errorCode = TM_EPROTOTYPE;
        goto zeroCopyRecvFromFinish;
    }
/* Check to see if it is a connected socket */
    if (socketEntryPtr->socFlags & TM_SOCF_CONNECTED)
    {
        errorCode = TM_EISCONN;
        goto zeroCopyRecvFromFinish;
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
            goto zeroCopyRecvFromFinish;
        }
        if (flags & TM_SOCF_NONBLOCKING)
        {
            errorCode = TM_EWOULDBLOCK;
            goto zeroCopyRecvFromFinish;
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
            /* Check for Data */
            if ((errorCode != TM_ENOERROR) || (packetPtr==TM_PACKET_NULL_PTR))
            {
                if (errorCode == TM_ENOERROR)
                {
                    errorCode = TM_EWOULDBLOCK;
                }
                goto zeroCopyRecvFromFinish;
            }
#else /* TM_PEND_POST_NEEDED */
            socketEntryPtr->socRecvError = 0;
            goto zeroCopyRecvFromFinish;
#endif /* TM_PEND_POST_NEEDED */
        }
    }
    if (packetPtr->pktChainDataLength > (ttPktLen)maxDataLength)
    {
        errorCode = TM_EMSGSIZE;
    }
    else
    {
        if (fromAddressPtr != TM_SOCKADDR_NULL_PTR)
        {
/* Save the from address */
            *fromAddressLengthPtr = sizeof(struct sockaddr_in);
            (tempSockAddr.sockInPtr)->sin_len = 
                sizeof(struct sockaddr_in);
            (tempSockAddr.sockInPtr)->sin_family=AF_INET;
            (tempSockAddr.sockInPtr)->sin_port=
                        (unsigned short)(packetPtr->pktSharedDataPtr->
                                                              dataPortNumber);
            tm_ip_copy(packetPtr->pktSrcIpAddress,
                       (tempSockAddr.sockInPtr)->sin_addr);
        }    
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
            retPacketPtr = tfGetSharedBuffer(TM_MAX_SEND_HEADERS_SIZE,
                                             packetPtr->pktChainDataLength,
                                             TM_16BIT_ZERO);
            if (retPacketPtr == TM_PACKET_NULL_PTR)
            {
                errorCode = TM_ENOBUFS;
                goto zeroCopyRecvFromFinish;
            }
            else
            {
/* If the user is not peeking */
                if ((flags & MSG_PEEK) == 0)
                {
/* Remove the packet from the receive queue, user owns the packet */
                    socketEntryPtr->socReceiveQueueNextPtr=
                                                   packetPtr->pktChainNextPtr;
/* Update receive queue size */
                    socketEntryPtr->socRecvQueueBytes -= (tt32Bit)copyCount;
/* User owns the packet and is allowed to free it */
                    retPacketPtr->pktUserFlags = TM_PKTF_USER_OWNS;
                }
                else
/* If the user is peeking */
                {
/*
 * Link in the new allocated non fragmented shared buffer in the receive
 * queue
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
/* Remove the packet from the receive queue, user owns the packet */
                socketEntryPtr->socReceiveQueueNextPtr =
                                                   packetPtr->pktChainNextPtr;
/* Update receive queue size */
                socketEntryPtr->socRecvQueueBytes -= (tt32Bit)copyCount;
/* User owns the packet and is allowed to free it */
                retPacketPtr->pktUserFlags = TM_PKTF_USER_OWNS;
            }
        }
    }
zeroCopyRecvFromFinish:
    if (errorCode == TM_ENOERROR) /* no error */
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
}
