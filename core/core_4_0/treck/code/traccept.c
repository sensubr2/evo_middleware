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
 * Description: BSD Sockets Interface   (accept)
 *
 * Filename: traccept.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:04:16  $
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
#ifdef TM_LOCK_NEEDED
#include "trglobal.h"
#endif /* TM_LOCK_NEEDED */

#ifdef TM_USE_IPSEC
#include "trsecapi.h"
static int tfPostAccept(ttSocketEntryPtr socketEntryPtr);
#endif /* TM_USE_IPSEC */
 
/*
 * Get listening socket entry pointer (whose index is
 * socketDescriptor) from socket array.
 * Get an accepted socket from the queue of connection
 * requests of the listening socket, pending if
 * none is there and listening socket is non blocking.
 * If found, increase socBackLog of listening socket
 * Insert in the socket array. If no space available,
 * reset connection (tfTcpAbort())
 */
int accept(int                    listenSocketDescriptor,
           struct sockaddr TM_FAR *peerAddressPtr,
           int TM_FAR             *addressLengthPtr)
{
    ttTcpVectPtr                listenTcpVectPtr;
    ttTcpVectPtr                tcpVectPtr;
    ttSockAddrPtrUnion          peerAddressInPtr;
    int                         index;
    int                         errorCode;
    tt8Bit                      protocol;
    tt8Bit                      foundConReq;
#define listenSocketEntryPtr    ((ttSocketEntryPtr)listenTcpVectPtr)
#define socketEntryPtr          ((ttSocketEntryPtr)tcpVectPtr)

    errorCode = TM_ENOERROR;
    index = TM_SOCKET_ERROR; /* no accept socket descriptor yet */
    foundConReq = TM_8BIT_ZERO;

    listenTcpVectPtr = (ttTcpVectPtr)
                              tfSocketCheckValidLock(listenSocketDescriptor);

    if (listenTcpVectPtr != (ttTcpVectPtr)0)
    {
        if (    (peerAddressPtr == TM_SOCKADDR_NULL_PTR)
/* If user requested the address verify that there is room for the address */
             || (    (addressLengthPtr != (int TM_FAR *)0)
                  && ((*addressLengthPtr) >= (int)sizeof(struct sockaddr_in))) )
        {
            protocol = listenSocketEntryPtr->socProtocolNumber;
/* accept only supported for TCP */
            if (protocol == IP_PROTOTCP)
            {
                tcpVectPtr = listenTcpVectPtr;
                do
                {
                    if ( tm_16bit_all_bits_set(
                          listenSocketEntryPtr->socFlags,
                          TM_SOCF_LISTENING|TM_SOCF_IN_TREE|TM_SOCF_OPEN ) )
                    {
/* Listen socket is in the tree and in the array */
/*
 * Get a socket entry that has an established connection and has not been
 * open yet (no accept call on it yet) in the list of connection requests
 * off the listening socket.
 */
                        tcpVectPtr = listenTcpVectPtr->tcpsConReqNextPtr;
                        while (tcpVectPtr != listenTcpVectPtr)
                        {
/* Lock queued socket */
                            tm_call_lock_wait(&socketEntryPtr->socLockEntry);
/* find an established, non accepted socket */
                            if (    (tm_16bit_one_bit_set(
                                                    socketEntryPtr->socFlags,
                                                    TM_SOCF_CONNECTED))
                                 && (tm_16bit_bits_not_set(
                                                    socketEntryPtr->socFlags,
                                                    TM_SOCF_OPEN)) )
                            {
/*
 * Check out, to get ownersip, remove the accepted socket from the pending
 * queue.
 */
                                tm_socket_checkout(socketEntryPtr);
                                tfTcpRemoveConReq(tcpVectPtr, 0);
                                foundConReq = TM_8BIT_YES;
                                break; /* while */
                            }
/* Release lock */
                            tm_call_unlock(&socketEntryPtr->socLockEntry);
                            tcpVectPtr = tcpVectPtr->tcpsConReqNextPtr;
                        }
/* End of Get an established non accepted yet socket Entry */
                        if (foundConReq != TM_8BIT_ZERO)
                        {
                            break; /* do while */
                        }
                        if (tm_16bit_one_bit_set(
                                               listenSocketEntryPtr->socFlags,
                                               TM_SOCF_NONBLOCKING))
                        {
                            errorCode = TM_EWOULDBLOCK;
                        }
                        else
                        {
                            errorCode = tm_pend(
                                      &listenSocketEntryPtr->socRecvPendEntry,
                                      &listenSocketEntryPtr->socLockEntry );
                        }
                    }
                    else
                    {
                        errorCode = TM_EPERM;
                    }
                }
                while (    (tcpVectPtr == listenTcpVectPtr)
                        && (errorCode == TM_ENOERROR) );

                if (foundConReq != TM_8BIT_ZERO)
                {
/*
 * Unlock the listening socket, to prevent possible deadlock
 * when we lock the socket array in tfSocketArrayInsert().
 */
                    tm_call_unlock(&(listenSocketEntryPtr->socLockEntry));
/* listening socket is unlocked */
                    index = tfSocketArrayInsert(socketEntryPtr);
                    if (index != TM_SOC_NO_INDEX)
                    {
                        if (peerAddressPtr != TM_SOCKADDR_NULL_PTR)
                        {
/* copy the peeer IP address and port */
                            *addressLengthPtr = sizeof(struct sockaddr_in);
                            peerAddressInPtr.sockPtr = peerAddressPtr;
                            peerAddressInPtr.sockInPtr->sin_len =
                                                  sizeof(struct sockaddr_in);
                            peerAddressInPtr.sockInPtr->sin_family = AF_INET;
                            peerAddressInPtr.sockInPtr->sin_port =      
                                           socketEntryPtr->socPeerLayer4Port;
                            tm_ip_copy( socketEntryPtr->socPeerIpAddress,
                               peerAddressInPtr.sockInPtr->sin_addr );
                        }
#ifdef TM_USE_IPSEC
/* For TCP traffic, we need to do something after accept a connection request.
 * We need to modify the MSS according to the policy we are going to use.
 * Since we are going to query the policy, we also cache the inner most SA.
 */
                        errorCode = tfPostAccept(socketEntryPtr);
                        if(errorCode != TM_ENOERROR)
                        {
                            return errorCode;
                        }
#endif /* TM_USE_IPSEC*/

                    }
                    else
                    {
                        errorCode = TM_EMFILE;
/* No user to notify */
                        (void)tfTcpAbort(tcpVectPtr, 0);
                    }
/* unlock the accepted socket and check it in */
                    tm_socket_checkin_call_unlock(socketEntryPtr);
/* Relock the listening socket (it is unlocked at the bottom) */
                    tm_call_lock_wait(&(listenSocketEntryPtr)->socLockEntry);
                }
                else
                {
                    if (errorCode == TM_ENOERROR)
                    {
                        errorCode = TM_EWOULDBLOCK;
                    }
                }
            }
            else
            {
                errorCode = TM_EOPNOTSUPP;
            }
        }
        else
        {
            errorCode = TM_EINVAL;
        }
    }
    else
    {
        errorCode = TM_EBADF;
    }
/* Returns index if no error, otherwise returns errorCode */
    return tfSocketReturn(listenSocketEntryPtr, listenSocketDescriptor,
                          errorCode, index);
#undef listenSocketEntryPtr
#undef socketEntryPtr
}



#ifdef TM_USE_IPSEC
static int tfPostAccept(ttSocketEntryPtr socketEntryPtr)
{
    int                errorCode;
    ttIpsecSelector    selector;
    ttPolicyEntryPtr   plcyPtr;
    ttSadbRecordPtr    saPtr;
    ttSAListPtr*       slistPtrPtr;
    

    errorCode = TM_ENOERROR;
    tm_bzero(&selector, sizeof(selector));

    selector.selIpFlags = TM_SELECTOR_BOTHIP_HOST;
    selector.selLocIp1 = socketEntryPtr->socOurIfIpAddress;
    selector.selRemtIp1 = socketEntryPtr->socPeerIpAddress;
    selector.selLocPort = ntohs(socketEntryPtr->socOurLayer4Port);
    selector.selRemtPort = ntohs(socketEntryPtr->socPeerLayer4Port);
    selector.selProtocol = socketEntryPtr->socProtocolNumber; /* TCP */

    errorCode = tfIpsecPolicyQueryBySelector
        (0, &selector, &plcyPtr, TM_IPSEC_OUTBOUND);
    if(errorCode != TM_ENOERROR)
    {
        return errorCode;
    }

    if(plcyPtr->plcyAction == TM_IPSEC_POLICY_BYPASS)
    {
        socketEntryPtr->socFlags2 |= TM_SOCF2_IPSEC_BYPASS;
        goto COMMONRETURN;
    }
    else if(plcyPtr->plcyAction == TM_IPSEC_POLICY_DISCARD)
    {
        socketEntryPtr->socFlags2 |= TM_SOCF2_IPSEC_DISCARD;
        goto COMMONRETURN;
    }
    else if(plcyPtr->plcyAction == TM_IPSEC_POLICY_IPSEC)
    {
/* find the SA and cache it */
        errorCode = tfSadbRecordFind( 0, &selector, &saPtr,
            plcyPtr, plcyPtr->plcyContentPtr, TM_IPSEC_OUTBOUND);
        if(errorCode != TM_ENOERROR)
        {
            return errorCode;
        }

        slistPtrPtr = &(((ttIpsecEntryPtr)(tm_context(tvIpsecPtr)))->
            ipsecSocketCache[socketEntryPtr->socIndex]);
        *slistPtrPtr = tm_malloc(sizeof(ttSAList));
        if(*slistPtrPtr == (ttSAListPtr)0)
        {
            return TM_ENOBUFS;
        }
        else
        {
            (*slistPtrPtr)->saPtr = saPtr;
            (*slistPtrPtr)->saListNextPtr = (ttSAListPtr)0;
            saPtr->sadbCheckOut ++;
        }

/* modify our MSS */
        ((ttTcpVectPtr)socketEntryPtr)->tcpsEffSndMss = (tt16Bit) 
                    (((ttTcpVectPtr)socketEntryPtr)->tcpsEffSndMss -
                    plcyPtr->plcyHdrLen -
                    plcyPtr->plcyTrailerLen);
    }
    else
    {
/* Policy action error */
        errorCode = -1;
    }

COMMONRETURN:
    return errorCode;
}
#endif /* TM_USE_IPSEC */
