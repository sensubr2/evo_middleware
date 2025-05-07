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
 * Description: BSD Sockets Interface (recvfrom)
 *
 * Filename: trrecvfr.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Oct 24 2003 10:24:14  $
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

/*
 * Take some data from the receive queue and give it to the user 
 */
int recvfrom(int                     socketDescriptor, 
             char            TM_FAR *bufferPtr, 
             int                     bufferLength, 
             int                     flags,
             struct sockaddr TM_FAR *fromAddressPtr,
             int             TM_FAR *fromAddressLengthPtr)
{
    ttSocketEntryPtr   socketEntryPtr;
    ttPacketPtr        packetPtr;
    ttPktLen           copyCount;
    int                errorCode;
    ttPacketPtr        nxtPacketPtr;
	ttSockAddrPtrUnion tempSockAddr;
	int				   copyLength;

    tempSockAddr.sockPtr = fromAddressPtr; 

    errorCode = TM_ENOERROR;
    copyCount = (ttPktLen)0;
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
         || (    (fromAddressPtr != TM_SOCKADDR_NULL_PTR)
/*  and no room for the address */
              && (    (fromAddressLengthPtr == (int TM_FAR *)0)
                   || (*fromAddressLengthPtr < (int)sizeof(struct sockaddr_in)) ) ) )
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
    if (fromAddressPtr != TM_SOCKADDR_NULL_PTR)
    {
/* Save the from address */
        *fromAddressLengthPtr = sizeof(struct sockaddr_in);
        tempSockAddr.sockInPtr->sin_len = sizeof(struct sockaddr_in);
        tempSockAddr.sockInPtr->sin_family = AF_INET;
        tempSockAddr.sockInPtr->sin_port = (unsigned short)
			                         (packetPtr->pktSharedDataPtr->
                                                        dataPortNumber);
        tm_ip_copy(packetPtr->pktSrcIpAddress,
                                     tempSockAddr.sockInPtr->sin_addr);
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
        if (bufferLength > 0)
       	{
        	if (bufferLength > packetPtr->pktLinkDataLength)
       		{
           		copyLength = packetPtr->pktLinkDataLength;
       		} else {
        		copyLength = bufferLength;
  			}
			bufferLength -= copyLength;
#ifdef TM_TMS320_C3_C5
            if (socketEntryPtr->socOptions & SO_UNPACKEDDATA)
            {
                tm_bcopy_to_unpacked(
                               (ttConstVoidPtr)(packetPtr->pktLinkDataPtr),
                               (ttVoidPtr) bufferPtr,
                               copyLength);
            }
            else
#endif /* TM_TMS320_C3_C5 */
            {
            tm_bcopy((ttConstVoidPtr)(packetPtr->pktLinkDataPtr),
                     (ttVoidPtr)bufferPtr,
                     (unsigned)
                            tm_packed_byte_count(copyLength));
            }
        }
        nxtPacketPtr = packetPtr->pktLinkNextPtr;
        bufferPtr += tm_packed_byte_count(packetPtr->pktLinkDataLength);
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

recvfromFinish:
/*
 * If errorCode not set, will return copyCount, otherwise it will set
 * the errorCode in the user error array, and return TM_SOCKET_ERROR instead
 */
    return tfSocketReturn(socketEntryPtr, socketDescriptor,
                          errorCode, (int)copyCount);
}
