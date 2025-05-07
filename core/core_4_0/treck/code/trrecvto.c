/*
 * Copyright Notice:
 * Copyright Elmic Systems Inc. USA 1997, 1998, 1999, 2000, 2001
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems.
 * Copyright laws and International Treaties protect the contents of this
 * file.  Unauthorized use is prohibited.  All rights reserved.
 *
 * Description: BSD Sockets Interface (tfRecvFromTo)
 *
 * Filename: trrecvto.c
 * Author: Odile
 * Date Created: 12/14/00
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:40  $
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
 * tfRecvFromTo function description
 * Take some data from the receive queue and give it to the user.
 * Same as recvfrom, but takes 1 extra parameter to let the user get
 * the destination address of the packet.
 * Parameters
 * Parameter        Description
 * socketDescriptor the socket descriptor to use to recv data
 * bufferPtr        the buffer to store the received data
 * bufferLength     the length of the buffer to store the received data
 * flags            MSG_DONTWAIT: Don't wait for data
 *                  0: wait for data to come in
 * fromAddressPtr   where to store the address the data came from
 * addressLengthPtr length of the area pointed to by fromAddressPtr, or
 *                  toAddressPtr
 * toAddressPtr     where to store the address the data was sent to
 * Returns
 * Value            Meaning
 * >=0              Number of bytes actually sent on the socket
 * -1               an error occured, error can be retrieved with
 *                  tfGetSocketError()
 * tfGetSocketError will return:
 * TM_EBADF         The socket descriptor is invalid
 * TM_ENOBUFS       There was insufficient user memory available to complete
 *                  the operation
 * TM_EMSGSIZE      The message was too long
 * TM_EPROTOTYPE    TCP protocol requires usage of recv, not recvfrom
 * TM_EWOULDBLOCK   The socket is marked as non-blocking and
 *                  the recv operation would block
 */
int tfRecvFromTo( int                     socketDescriptor,
                  char            TM_FAR *bufferPtr,
                  int                     bufferLength,
                  int                     flags,
                  struct sockaddr TM_FAR *fromAddressPtr,
                  int             TM_FAR *addressLengthPtr,
                  struct sockaddr TM_FAR *toAddressPtr )
{
    ttSocketEntryPtr    socketEntryPtr;
    ttPacketPtr         packetPtr;
    ttPktLen            copyCount;
    int                 errorCode;
    ttPacketPtr         nxtPacketPtr;
	ttSockAddrPtrUnion  fromTempAddr;
	ttSockAddrPtrUnion  toTempAddr;

    errorCode = TM_ENOERROR;
    copyCount = (ttPktLen)0;
    fromTempAddr.sockPtr = fromAddressPtr; 
    toTempAddr.sockPtr = toAddressPtr; 
/* PARAMETER CHECK */
/* Map from socket descriptor to locked socket entry pointer */
    socketEntryPtr = tfSocketCheckValidLock(socketDescriptor);
    if ( socketEntryPtr == TM_SOCKET_ENTRY_NULL_PTR )
    {
        errorCode = TM_EBADF;
        goto recvfromFinish;
    }
    if (    (bufferPtr == (char TM_FAR *)0)
/* we allow bufferlength between 0 and 65534 on 16-bit architecture */
         || (bufferLength == -1)
         || (bufferLength == 0)
         || ((flags & ~TM_RECVFROM_FLAGS) != 0)
/* If user requested the address */
         || (    (    (fromAddressPtr != TM_SOCKADDR_NULL_PTR)
                   || (toAddressPtr != TM_SOCKADDR_NULL_PTR) )
/*  and no room for the address */
              && (    (addressLengthPtr == (int TM_FAR *)0)
                   || (*addressLengthPtr < (int)sizeof(struct sockaddr_in)) ) ) )
    {
        errorCode = TM_EINVAL;
        goto recvfromFinish;
    }
    
/*Check to see if it is a TCP socket */
    if (socketEntryPtr->socProtocolNumber == IP_PROTOTCP)
    {
        errorCode = TM_EPROTOTYPE;
        goto recvfromFinish;
    }
/* Check to see if it is a connected socket */
    if (socketEntryPtr->socFlags & TM_SOCF_CONNECTED)
    {
        errorCode = TM_EISCONN;
        goto recvfromFinish;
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
            goto recvfromFinish;
        }
        if (flags & TM_SOCF_NONBLOCKING)
        {
            errorCode = TM_EWOULDBLOCK;
            goto recvfromFinish;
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
                goto recvfromFinish;
            }
#else /* TM_PEND_POST_NEEDED */
            socketEntryPtr->socRecvError = 0;
            goto recvfromFinish;
#endif /* TM_PEND_POST_NEEDED */
        }
    }
    if (packetPtr->pktChainDataLength > (ttPktLen)bufferLength)
    {
        errorCode = TM_EMSGSIZE;
    }
    else
    {
        if (fromAddressPtr != TM_SOCKADDR_NULL_PTR)
        {
/* Save the from address */
            *addressLengthPtr = sizeof(struct sockaddr_in);
            fromTempAddr.sockInPtr->sin_len = sizeof(struct sockaddr_in);
            fromTempAddr.sockInPtr->sin_family=AF_INET;
            fromTempAddr.sockInPtr->sin_port=(unsigned short)
				                      (packetPtr->pktSharedDataPtr->
                                                              dataPortNumber);
            tm_ip_copy(packetPtr->pktSrcIpAddress,
                        fromTempAddr.sockInPtr->sin_addr);
        }    
        if (toAddressPtr != TM_SOCKADDR_NULL_PTR)
        {
/* Save the to address */
            *addressLengthPtr = sizeof(struct sockaddr_in);
            toTempAddr.sockInPtr->sin_len = sizeof(struct sockaddr_in);
            toTempAddr.sockInPtr->sin_family=AF_INET;
/* Destination port */
            toTempAddr.sockInPtr->sin_port=(unsigned short)
                (socketEntryPtr->socOurLayer4Port);
/* Destination IP address extracted from the IP header */
            tm_ip_copy(packetPtr->pktDestIpAddress,
                       toTempAddr.sockInPtr->sin_addr);
        }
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
            tm_bcopy((ttConstVoidPtr)(packetPtr->pktLinkDataPtr),
                     (ttVoidPtr)bufferPtr,
                     (unsigned)
                          (tm_packed_byte_count(packetPtr->pktLinkDataLength)));
            nxtPacketPtr = packetPtr->pktLinkNextPtr;
            bufferPtr += packetPtr->pktLinkDataLength;
/* Since we copied the whole data area, free it if the user is not peeking */
            if ((flags & MSG_PEEK) == 0)
            {
                tfFreeSharedBuffer(packetPtr, TM_SOCKET_LOCKED);
            }
/* 
 * For Datagram protocols, Keep the datagram boundry 
 */
            packetPtr = nxtPacketPtr;
        } while (packetPtr != TM_PACKET_NULL_PTR);
    }

recvfromFinish:
/*
 * If errorCode not set, will return copyCount, otherwise it will set
 * the errorCode in the user error array, and return TM_SOCKET_ERROR instead
 */
    return tfSocketReturn(socketEntryPtr, socketDescriptor,
                          errorCode, (int)copyCount);
}
