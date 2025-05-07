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
 * Description: BSD Sockets Interface (tfZeroCopySendTo)
 *
 * Filename: trzsndto.c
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
/* JNS start */
#include "trdebug.h"
int badger;
/* JNS end */

/* 
 * Send some data on the network
 */
int tfZeroCopySendTo (int                          socketDescriptor,
                      ttUserMessage                 bufferHandle,
                      int                           bufferLength,
                      int                           flags,
                      const struct sockaddr TM_FAR *toAddressPtr,
                      int                           toAddressLength)
{
    ttSocketEntryPtr    socketEntryPtr;
    tt8Bit              needFreePacket;
    int                 retCode;
    int                 errorCode;
#ifdef TM_TMS320_C3_C5
    ttPacketPtr         newPacketPtr;
#endif /* TM_TMS320_C3_C5 */
    ttSockAddrPtrUnion  tempSockAddr;
    
    tempSockAddr.sockPtr = (struct sockaddr TM_FAR *)toAddressPtr;
    errorCode = TM_ENOERROR;
    needFreePacket = TM_8BIT_YES;
/* PARAMETER CHECK */
/* Map from socket descriptor to locked socket entry pointer */
    socketEntryPtr = tfSocketCheckValidLock(socketDescriptor);
    if ( socketEntryPtr == TM_SOCKET_ENTRY_NULL_PTR )
    {
        errorCode = TM_EBADF;
        goto zeroCopySendToFinish;
    }
    if (    (bufferHandle == (ttUserMessage)0)
         || ( !(   ((ttPacketPtr)bufferHandle)->pktUserFlags
                 & TM_PKTF_USER_OWNS ) ) )
    {
        errorCode = TM_EFAULT;
/* Not a zero copy buffer handle */
        needFreePacket = TM_8BIT_ZERO;
        goto zeroCopySendToFinish;
    }

/* JNS start */
	if((toAddressPtr == (const struct sockaddr TM_FAR *)0))
	{
		DEBUG_ERROR("Bugger ! :toAddressPtr", 0, 0, 0);
	}
	badger = sizeof(struct sockaddr_in);

	if(((unsigned)toAddressLength < badger))
	{
		DEBUG_ERROR("Bugger ! :toAddressLength <", EBS_INT1, badger, 0);
	}
	if( ((flags & MSG_OOB))
         || ((flags & ~TM_ZEROCOPYSENDTO_FLAGS) != 0))
	{
		DEBUG_ERROR("Bugger ! :OOB/zcst flags", 0, 0, 0);
	}
/* JNS end */

    if (    (bufferLength == -1)
         || (bufferLength == 0)
         || ((flags & MSG_OOB))
         || ((flags & ~TM_ZEROCOPYSENDTO_FLAGS) != 0)
         || (toAddressPtr == (const struct sockaddr TM_FAR *)0)
         || ((unsigned)toAddressLength < sizeof(struct sockaddr_in)) )
    {
        errorCode = TM_EINVAL;
        goto zeroCopySendToFinish;
    }
/* Check to see if it is a TCP socket */
    if (socketEntryPtr->socProtocolNumber == IP_PROTOTCP)
    {
        errorCode = TM_EPROTOTYPE;
        goto zeroCopySendToFinish;
    }
/* Check to see if it is a connected socket */
    if (socketEntryPtr->socFlags & TM_SOCF_CONNECTED)
    {
        errorCode = TM_EISCONN;
        goto zeroCopySendToFinish;
    }
    if ((tt32Bit)bufferLength > socketEntryPtr->socMaxSendQueueBytes)
    {
        errorCode = TM_EMSGSIZE;
        goto zeroCopySendToFinish;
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
/* User stil owns the buffer */
            needFreePacket = TM_8BIT_ZERO;
            errorCode = TM_EWOULDBLOCK;
            goto zeroCopySendToFinish;
        }
        else
        {
/* loop until we have enough room for the entire datagram */
            do
            {
#ifdef TM_PEND_POST_NEEDED
                errorCode = tm_pend(&socketEntryPtr->socSendPendEntry,
                                    &socketEntryPtr->socLockEntry);
                if (errorCode != TM_ENOERROR)
                {
                    goto zeroCopySendToFinish;
                }
#else /* TM_PEND_POST_NEEDED */
                goto zeroCopySendToFinish;
#endif /* TM_PEND_POST_NEEDED */
            } while(socketEntryPtr->socSendQueueBytes
                    + (tt32Bit)bufferLength >
                                        socketEntryPtr->socMaxSendQueueBytes);
        }            
    }        
    tm_ip_copy((ttIpAddress)(tempSockAddr.sockInPtr->sin_addr),
            socketEntryPtr->socPeerIpAddress);
    socketEntryPtr->socPeerLayer4Port=(ttIpPort)
            (tempSockAddr.sockInPtr->sin_port);
    if ((flags & MSG_SCATTERED) == 0)
    {
/* Load the sizes of the packet */
        ((ttPacketPtr)bufferHandle)->pktChainDataLength =
                                                      (ttPktLen)bufferLength;
        ((ttPacketPtr)bufferHandle)->pktLinkDataLength =
                                                      (ttPktLen)bufferLength;
    }
    ((ttPacketPtr)bufferHandle)->pktSharedDataPtr->dataUserDataLength =
                                                       (ttPktLen)bufferLength;

#ifdef TM_TMS320_C3_C5
    if (socketEntryPtr->socOptions & SO_UNPACKEDDATA)
    {
        newPacketPtr = tfGetSharedBuffer(TM_MAX_SEND_HEADERS_SIZE,
                                         (ttPktLen)bufferLength,
                                         TM_16BIT_ZERO);
        if (newPacketPtr != (ttPacketPtr) 0)
        {        

            tm_bcopy_to_packed(((ttPacketPtr)bufferHandle)->pktLinkDataPtr,
                               newPacketPtr->pktLinkDataPtr,
                               bufferLength);
        }


        tfFreeZeroCopyBuffer(bufferHandle);
        bufferHandle = (ttUserMessage) newPacketPtr;

        if (bufferHandle == (ttUserMessage) 0)
        {
            goto zeroCopySendToFinish;
        }
    }
#endif /* TM_TMS320_C3_C5 */

/* Send the data. The tfSocketSend thread owns the buffer */
    needFreePacket = TM_8BIT_ZERO;
    errorCode = tfSocketSend(socketEntryPtr, (ttPacketPtr)bufferHandle,
                             (ttPktLen)bufferLength, flags);

zeroCopySendToFinish:
/*
 * If errorCode not set, will return bufferLength, otherwise it will set
 * the errorCode in the user error array, and return TM_SOCKET_ERROR instead
 */
    retCode = tfSocketReturn(socketEntryPtr, socketDescriptor,
                             errorCode, bufferLength);
/* If buffer has not been freed up */
    if ( needFreePacket != TM_8BIT_ZERO)
    {
        (void)tfFreeZeroCopyBuffer(bufferHandle);
    }
    return retCode;
} 
