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
 * Description: BSD Sockets Interface (tfClose)
 *
 * Filename: trclose.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:04:14  $
 * Author:
 * Version:  $Revision:   1.4  $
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
#include "trglobal.h"

#ifdef TM_USE_IPSEC
#include "tripsec.h"
#endif /* TM_USE_IPSEC */


/* 
 * User call to close a socket
 */
int tfClose(int socketDescriptor)
{
    ttSocketEntryPtr    socketEntryPtr;
#ifdef TM_LOCK_NEEDED
    ttLockEntryPtr      cacheLockPtr;
#endif /* TM_LOCK_NEEDED */
    ttSocketEntryPtr    cacheSocketPtr;
    ttSocketEntryPtrPtr cacheSocketPtrPtr;
    ttPacketPtr         packetPtr;
    tt8Bit              protocol;
    int                 errorCode;
    int                 retCode;
    int                 abortTheConnection;
#ifdef TM_USE_IPSEC
    ttSAListPtr         salistPtr;
    ttSAListPtr         nextSalistPtr;
#endif /* TM_USE_IPSEC */

/* No more user access */
    errorCode = TM_ENOERROR;

/* Parameter check */
    socketEntryPtr = tfSocketCheckValidLock(socketDescriptor);

    if (socketEntryPtr != TM_SOCKET_ENTRY_NULL_PTR)
    {
/* socketEntryPtr non nil, socket is not closed yet */
        protocol = socketEntryPtr->socProtocolNumber;

/* Check if tfClose is really a TCP abort call */
        if (    (protocol == IP_PROTOTCP)
             && (tm_16bit_one_bit_set(socketEntryPtr->socOptions, SO_LINGER))
             && (socketEntryPtr->socLingerTime == TM_16BIT_ZERO) )
/* If linger option on with timeout of 0, we abort the connection */
        {
            abortTheConnection = 1;
        }
        else
        {
            abortTheConnection = 0;
        }
/* 
 * If socket is not in the process of closing already, and if the socket is 
 * not closed.
 * (Both TM_SOCF_CLOSING and TM_SOCF_OPEN give us re-entrancy protection for
 *  close.)
 */
        if (    ( tm_16bit_bits_not_set(socketEntryPtr->socFlags,
                                        TM_SOCF_CLOSING))
             && (tm_16bit_one_bit_set(socketEntryPtr->socFlags,
                                      TM_SOCF_OPEN)) )
        {
/* Socket is closing. No more data can be put into send queue */
            socketEntryPtr->socFlags |=   TM_SOCF_CLOSING
                                        | TM_SOCF_NO_MORE_SEND_DATA;
/*
 * Notify any pending read/write/select that socket is closing (in case
 * close is issued from another task).
 */
            tfSocketNotify(socketEntryPtr, TM_SELECT_READ|TM_SELECT_WRITE,
                                           0,
                                           TM_ESHUTDOWN);
            if (protocol != IP_PROTOTCP)
            {
#ifdef TM_ERROR_CHECKING
                if (socketEntryPtr->socOwnerCount < 3)
                {
                    tfKernelError("tfClose", "socket has wrong ownership");
                }
#endif /* TM_ERROR_CHECKING */
/*
 * remove from socket array. No longer accessible to the user. 
 */
                tfSocketArrayDelete(socketEntryPtr);
/* Remove entry from the tree */
                retCode = tfSocketTreeDelete(socketEntryPtr, TM_16BIT_ZERO);

                if (retCode == TM_SOC_RB_OKAY)
                {
/*
 * Reset an non TCP incoming protocol socket cache if it matches the
 * closing socket:
 * . Find protocol socket entry cache.
 * . If there is a protocol socket entry cache:
 *    .. Unlock socketEntryPtr (to avoid deadlock with protocol cache
 *       lock)
 *    .. Lock the cache.
 *    .. If there is a match:
 *       ... reset the cache
 *       ... update socket owner count with socket lock on (locking, unlocking
 *           socketEntryPtr
 *       ... unlock the cache 
 *    .. Relock socketEntryPtr.
 */
/* Need to unlock to avoid deadlock with cache lock */
                    switch (protocol)
                    {
                        case IPPROTO_UDP:
/* UDP cache lock */
#ifdef TM_LOCK_NEEDED
                            cacheLockPtr = &tm_context(tvUdpCacheLock);
#endif /* TM_LOCK_NEEDED */
                            cacheSocketPtr = tm_context(tvUdpSocketPtr);
                            cacheSocketPtrPtr = &tm_context(tvUdpSocketPtr);
                            break;

                        default:
/* Raw socket cache lock */
#ifdef TM_LOCK_NEEDED
                            cacheLockPtr = &tm_context(tvRawCacheLock);
#endif /* TM_LOCK_NEEDED */
                            cacheSocketPtr = tm_context(tvRawSocketPtr);
                            cacheSocketPtrPtr = &tm_context(tvRawSocketPtr);
                            break;
        
                    }

                    tm_call_unlock(&socketEntryPtr->socLockEntry);
                    tm_call_lock_wait(cacheLockPtr);
                    if (socketEntryPtr == cacheSocketPtr)
                    {
/*
 * Socketentry is unlocked. Since the closing thread owns the socket, we do
 * not have to worry about checkout and checkin.
 */
                        tm_call_lock_wait(&socketEntryPtr->socLockEntry);
                        socketEntryPtr->socOwnerCount--;
                        tm_call_unlock(&socketEntryPtr->socLockEntry);
/* Reset the cache socket pointer */
                        *cacheSocketPtrPtr = TM_SOCKET_ENTRY_NULL_PTR;
                    }
                    tm_call_unlock(cacheLockPtr);
/* Re-lock the entry */
                    tm_call_lock_wait(&socketEntryPtr->socLockEntry);

                }
#ifdef TM_ERROR_CHECKING
                else
                {
                    tfKernelError("tfClose",
                                  "Could not delete socket from tree");
                }
#endif /* TM_ERROR_CHECKING */
/* socket entry no longer accessible from UDP/ICMP */
/* Remove queue of packets from the receive queue */
                packetPtr = socketEntryPtr->socReceiveQueueNextPtr;
                socketEntryPtr->socReceiveQueueNextPtr =
                                                       TM_PACKET_NULL_PTR;
/* Free all the packets in the receive queue */
                tfFreeChainPacket(packetPtr, TM_SOCKET_LOCKED);
            }
            else
            {
/*
 * Let TCP deal with
 * 1. Linger/non-blocking
 * 2. Sending a FIN if TCP state allows it.
 * 3. tfSocketTreeDelete (when TCP state transitions to CLOSED),
 * 4. tfSocketArrayDelete, and freeing outstanding receive and
 *    send packets, and close CB function (when TCP state transitions to
 *    either FIN_WAIT2 with no retransmit data, or TIME_WAIT or CLOSED)
 */
                if (abortTheConnection == 0)
                {
                    errorCode = tfTcpClose((ttTcpVectPtr)socketEntryPtr);
                    if (errorCode == TM_ESHUTDOWN)
                    {
/* Do not generate an error if shutdown has been called */
                        errorCode = TM_ENOERROR;
                    }
                }
            }
        }
        else
        {
/* tfClose has already been called */
            errorCode = TM_EALREADY;
        }
        if (abortTheConnection != 0)
        {
/*
 * Let TCP deal with
 * 1. Sending a RESET if TCP state allows it.
 * 2. tfSocketTreeDelete
 * 3. tfSocketArrayDelete, and freeing outstanding receive and
 *    send packets, and close CB function.
 * Note that even if tfClose had been called before, we allow the
 * user to abort the connection.
 */
            errorCode = tfTcpAbort( (ttTcpVectPtr)socketEntryPtr, 
                                    TM_ECONNABORTED );
        }
    }
    else
    {
        errorCode = TM_EBADF;
    }

#ifdef TM_USE_IPSEC
    if(socketEntryPtr != (ttSocketEntryPtr)0)
    {
/* for TCP socket, we queued the SA for this socket, now need clearing */
        if( socketEntryPtr->socProtocolNumber == IP_PROTOTCP && 
            socketEntryPtr->socIndex != TM_SOC_NO_INDEX)
        {
            salistPtr = ((ttIpsecEntryPtr)tm_context(tvIpsecPtr))->
                ipsecSocketCache[socketEntryPtr->socIndex];
            while(salistPtr != (ttSAListPtr)0)
            {
                nextSalistPtr = salistPtr->saListNextPtr;
                tm_free(salistPtr);
                salistPtr = nextSalistPtr;
            }

            ((ttIpsecEntryPtr)tm_context(tvIpsecPtr))->
                ipsecSocketCache[socketEntryPtr->socIndex] = 
                (ttSAListPtr)0;

        }
    }
#endif /* TM_USE_IPSEC */

    return tfSocketReturn(socketEntryPtr, socketDescriptor,
                          errorCode, TM_ENOERROR);
}
