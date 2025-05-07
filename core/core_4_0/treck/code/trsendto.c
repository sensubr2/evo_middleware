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
 * Description: BSD Sockets Interface (sendto)
 *
 * Filename: trsendto.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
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
 * Send some data on the network
 */
int sendto (int                           socketDescriptor,
            char                  TM_FAR *bufferPtr,
            int                           bufferLength,
            int                           flags,
            const struct sockaddr TM_FAR *toAddressPtr,
            int                           toAddressLength)
{
    ttSocketEntryPtr    socketEntryPtr;
    int                 errorCode;
    ttPacketPtr         newPacketPtr;
    ttSockAddrPtrUnion  toSockAddr;

    errorCode = TM_ENOERROR;
	
    toSockAddr.sockPtr = (struct sockaddr TM_FAR *)toAddressPtr; 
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
         || (toAddressLength < (int)sizeof(struct sockaddr_in)) )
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
    tm_ip_copy((ttIpAddress)
               (toSockAddr.sockInPtr->sin_addr),
               socketEntryPtr->socPeerIpAddress);
    socketEntryPtr->socPeerLayer4Port=(ttIpPort)
               (toSockAddr.sockInPtr->sin_port);
/* Copy the data */
#ifdef TM_TMS320_C3_C5
    if (socketEntryPtr->socOptions & SO_UNPACKEDDATA)
    {
        tm_bcopy_to_packed((ttConstVoidPtr)bufferPtr,
                           (ttVoidPtr)(newPacketPtr->pktLinkDataPtr),
                           bufferLength); 
    }
    else
#endif /* TM_TMS320_C3_C5 */
    {

    tm_bcopy((ttConstVoidPtr)bufferPtr,
             (ttVoidPtr)(newPacketPtr->pktLinkDataPtr),
             (unsigned)tm_packed_byte_count(bufferLength));
    }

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

