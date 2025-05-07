/*
 * Copyright Notice:
 * Copyright Elmic Systems Inc. USA 1997, 1998, 1999, 2000, 2001
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems.
 *
 * Description: BSD Sockets Interface (tfSendToFrom)
 *
 * Filename: trsendfr.c
 * Author: Odile
 * Date Created: 12/14/00
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:34  $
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
 * tfSendToFrom function description
 * Same as sendto, but takes 1 extra parameter to let the user specify
 * the source address.
 * Parameters
 * Parameter        Description
 * socketDescriptor The socket descriptor to use to send data
 * bufferPtr        The buffer to send
 * bufferLength     The length of the buffer to send
 * flags            MSG_DONTWAIT: Don't wait for room in the socket send queue
 *                  0: wait for room in the socket send queue
 * toAddressPtr     The address to send the data to
 * addressLength    The length of the area pointed to by toAddressPtr, or
 *                  fromAddressPtr
 * fromAddressPtr   The address to send the data from
 * Returns
 * Value            Meaning
 * >=0              Number of bytes actually sent on the socket
 * -1               An error occured, error can be retrieved with
 *                  tfGetSocketError()
 * tfGetSocketError will return:
 * TM_EBADF         The socket descriptor is invalid
 * TM_ENOBUFS       There was insufficient user memory available to complete
 *                  the operation
 * TM_EMSGSIZE      The message was too long
 * TM_EPROTOTYPE    TCP protocol requires usage of send, not sendto
 * TM_EWOULDBLOCK   The socket is marked as non-blocking and
 *                  the send operation would block
 */
int tfSendToFrom ( int                           socketDescriptor,
                   char                  TM_FAR *bufferPtr,
                   int                           bufferLength,
                   int                           flags,
                   const struct sockaddr TM_FAR *toAddressPtr,
                   int                           addressLength,
                   const struct sockaddr TM_FAR *fromAddressPtr )
{
    ttSocketEntryPtr           socketEntryPtr;
    int                        errorCode;
    ttPacketPtr                newPacketPtr;
    ttSockAddrPtrUnion         toSockAddr;
    ttSockAddrPtrUnion         fromSockAddr;
    
    errorCode = TM_ENOERROR;
    toSockAddr.sockPtr = (struct sockaddr TM_FAR *)toAddressPtr; 
    fromSockAddr.sockPtr = (struct sockaddr TM_FAR *)fromAddressPtr; 
	
/* PARAMETER CHECK */
/* Map from socket descriptor to locked socket entry pointer */
    socketEntryPtr = tfSocketCheckValidLock(socketDescriptor);
    if ( socketEntryPtr == TM_SOCKET_ENTRY_NULL_PTR )
    {
        errorCode = TM_EBADF;
        goto sendtoFinish;
    }
    if (    (bufferPtr == (char TM_FAR *)0)
/* we allow bufferlength between 0 and 65534 on 16-bit architecture */
         || (bufferLength == -1) 
         || (bufferLength == 0)
         || ((flags & ~TM_SENDTO_FLAGS) != 0)
         || (toAddressPtr == (const struct sockaddr TM_FAR *)0)
         || (addressLength < (int)sizeof(struct sockaddr_in)) )
    {
        errorCode = TM_EINVAL;
        goto sendtoFinish;
    }
    
    errorCode = socketEntryPtr->socSendError;
    if (errorCode != TM_ENOERROR)
    {
        socketEntryPtr->socSendError = 0;
        goto sendtoFinish;
    }

/* Check to see if it is a TCP socket */
    if (socketEntryPtr->socProtocolNumber == (tt8Bit)IP_PROTOTCP)
    {
        errorCode = TM_EPROTOTYPE;
        goto sendtoFinish;
    }
/* Check to see if it is a connected socket */
    if (socketEntryPtr->socFlags & TM_SOCF_CONNECTED)
    {
        errorCode = TM_EISCONN;
        goto sendtoFinish;
    }
    if ((tt32Bit)bufferLength > socketEntryPtr->socMaxSendQueueBytes)
    {
        errorCode = TM_EMSGSIZE;
        goto sendtoFinish;
    }
/* If user did not set any wait/dontwait flag */
    if ((flags & TM_SOCF_MSG_WAIT_FLAGS) ==  0)
    {
/* use the socket default */
        flags |= (socketEntryPtr->socFlags & TM_SOCF_NONBLOCKING);
    }
    if (socketEntryPtr->socSendQueueBytes + (tt32Bit)bufferLength >
            socketEntryPtr->socMaxSendQueueBytes)
    {
        if (flags & TM_SOCF_NONBLOCKING)
        {
            errorCode = TM_EWOULDBLOCK;
            goto sendtoFinish;
        }
        else
        {
/* loop until we have enough room for the entire datagram */
#ifdef TM_PEND_POST_NEEDED
            do
            {
                errorCode = tm_pend(&socketEntryPtr->socSendPendEntry,
                                    &socketEntryPtr->socLockEntry);
                if (errorCode != TM_ENOERROR)
                {
                    socketEntryPtr->socSendError = 0;
                    goto sendtoFinish;
                }
            } while( socketEntryPtr->socSendQueueBytes +
                     (tt32Bit)bufferLength >
                                        socketEntryPtr->socMaxSendQueueBytes);
#else /* TM_PEND_POST_NEEDED */
            socketEntryPtr->socSendError = 0;
            goto sendtoFinish;
#endif /* TM_PEND_POST_NEEDED */
        }            
    }        
    newPacketPtr = tfGetSharedBuffer(TM_MAX_SEND_HEADERS_SIZE,
                                     (ttPktLen)bufferLength,
                                     TM_16BIT_ZERO);
    if (newPacketPtr == TM_PACKET_NULL_PTR)
    {
        errorCode = TM_ENOBUFS;
        goto sendtoFinish;
    }
    tm_ip_copy((ttIpAddress)(toSockAddr.sockInPtr->sin_addr),
                           socketEntryPtr->socPeerIpAddress);
    socketEntryPtr->socPeerLayer4Port=(ttIpPort)(toSockAddr.sockInPtr->sin_port);
    if (fromAddressPtr != (const struct sockaddr TM_FAR *)0)
    {
        tm_ip_copy((ttIpAddress)(fromSockAddr.sockInPtr->sin_addr),
             socketEntryPtr->socOurIfIpAddress);
    }
/* Copy the data */
    tm_bcopy((ttConstVoidPtr)bufferPtr,
             (ttVoidPtr)(newPacketPtr->pktLinkDataPtr),
             (unsigned)tm_packed_byte_count(bufferLength));
    errorCode = tfSocketSend(socketEntryPtr,newPacketPtr,
                             (unsigned)bufferLength,flags);
sendtoFinish:
/*
 * tfSocketReturn will return TM_SOCKET_ERROR if errorCode is set, otherwise
 * it will return bufferLength.
 */
    return tfSocketReturn(socketEntryPtr, socketDescriptor,
                          errorCode, bufferLength);
} 

