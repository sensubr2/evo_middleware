/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: Red-Black Tree Support for sockets
 * Sockets are sorted in the Red-Black tree by Port Number
 * and the Layer 4 Protocol for connection-less sockets.
 * For connection-oriented sockets, sockets are also sorted by remote
 * IP address and remote IP port.
 *
 * Filename: trsockrb.c
 * Author: Paul
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:30  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 


/*
 * Include
 */

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* Intramodule includes */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"

/*
 * Local macros
 */


#define tm_tcpvect_alloc() (ttTcpVectPtr)tm_recycle_alloc( \
                                         sizeof(ttTcpVect),    \
                                         TM_RECY_TCPVEC)
#define tm_soc_alloc()      (ttSocketEntryPtr)tm_recycle_alloc( \
                                         sizeof(ttSocketEntry), \
                                         TM_RECY_SOCKET)


/*
 * Local functions
 */

#ifdef TM_OPTIMIZE_SPEED
void tfSocketRbLeftRotate(ttSocketEntryPtrPtr  socketRootPtr,
                          ttSocketEntryPtr     socketPtr);
                          
void tfSocketRbRightRotate(ttSocketEntryPtrPtr socketRootPtr,
                           ttSocketEntryPtr    socketPtr);
ttSocketEntryPtr tfSocketRbLookup( ttSocketEntryPtrPtr socketRootPtrPtr,
                                   tt32Bit             redBlackKey,
                                   ttIpAddress         remoteIpAddress,
                                   ttIpPort            remotePortNumber,
                                   tt16Bit             flag );
#define tm_socket_rb_lookup(socketRootPtr, redBlackKey, remoteIpAddress, \
                            remotePortNumber, flag)                      \
    tfSocketRbLookup(&socketRootPtr, redBlackKey, remoteIpAddress,       \
                     remotePortNumber, flag)
#else /* !TM_OPTIMIZE_SPEED */
ttSocketEntryPtr tfSocketRbLookup( ttSocketEntryPtr socketRootPtr,
                                   tt32Bit          redBlackKey,
                                   ttIpAddress      remoteIpAddress,
                                   ttIpPort         remotePortNumber,
                                   tt16Bit          flag );
#define tm_socket_rb_lookup(socketRootPtr, redBlackKey, remoteIpAddress, \
                            remotePortNumber, flag)                      \
    tfSocketRbLookup(socketRootPtr, redBlackKey, remoteIpAddress,        \
                     remotePortNumber, flag)
#endif /* TM_OPTIMIZE_SPEED */
                           
ttSocketEntryPtr tfSocketRbInsert( ttSocketEntryPtrPtr socketRootPtr,
                                   ttSocketEntryPtr    socketPtr );
                     
void tfSocketRbDelete(ttSocketEntryPtrPtr       socketRootPtr,
                      ttSocketEntryPtr          socketPtr);

#ifdef TM_OPTIMIZE_SPEED
#define TM_RB_RED   1
#define TM_RB_BLACK 0
#endif /* TM_OPTIMIZE_SPEED */

/*
 * Allocate a new Socket Node. Make sure that we do not exceed the
 * maximum number of open sockets.
 */
ttSocketEntryPtr tfSocketAllocate ( tt8Bit   protocol,
                                    ttIntPtr errorCodePtr )
{
    ttSocketEntryPtr newSocketPtr;
    ttTcpVectPtr     newTcpVectPtr;
    int              errorCode;

/* LOCK the tvNumberOpenSockets variable */
    tm_call_lock_wait(&tm_context(tvSocketOpenLock));
    errorCode = TM_ENOBUFS;
    if (tm_context(tvNumberOpenSockets) < tm_context(tvMaxNumberSockets))
/* If array is not full */
    {
/* LOCK the recycle list */
        if (protocol == (tt8Bit)IP_PROTOTCP)
        {
            newTcpVectPtr = tm_tcpvect_alloc();
            if (newTcpVectPtr == (ttTcpVectPtr)0)
            {
                 tm_call_unlock(&tm_context(tvSocketOpenLock));
#ifdef TM_ERROR_CHECKING
                 tfKernelError("tfSocketCreate",
                   "Unable to Allocate Memory for TCP socket from Kernel/OS");
#endif /* TM_ERROR_CHECKING */
                 newSocketPtr = (ttSocketEntryPtr)0;
                 goto socketAllocateFinish;
            }
            tfTcpVectInit(newTcpVectPtr);
            newSocketPtr = &(newTcpVectPtr->tcpsSocketEntry);
        }
        else
        {
            newSocketPtr = tm_soc_alloc();
            if (newSocketPtr == TM_SOCKET_ENTRY_NULL_PTR)
            {
                 tm_call_unlock(&tm_context(tvSocketOpenLock));
#ifdef TM_ERROR_CHECKING
                 tfKernelError("tfSocketCreate",
                 "Unable to Allocate Memory for Socket Entry from Kernel/OS");
#endif /* TM_ERROR_CHECKING */
                 goto socketAllocateFinish;
            }
            newSocketPtr->socRecvCopyFraction =
                                            tm_context(tvDefRecvCopyFraction);
        }
        newSocketPtr->socOwnerCount = 1;
        newSocketPtr->socProtocolNumber = protocol;
/* Not in socket array yet */
        newSocketPtr->socIndex = TM_SOC_NO_INDEX;
/* Load up the socket with defaults */
        newSocketPtr->socMaxRecvQueueBytes = tm_context(tvDefRecvQueueBytes);
        newSocketPtr->socMaxSendQueueBytes = tm_context(tvDefSendQueueBytes);
        newSocketPtr->socLowSendQueueBytes =
                           tm_send_low_water(tm_context(tvDefSendQueueBytes));
        newSocketPtr->socLowRecvQueueBytes =
                           tm_recv_low_water(tm_context(tvDefRecvQueueBytes));
        newSocketPtr->socIpTtl = tm_context(tvIpDefTtl);
        newSocketPtr->socIpMcastTtl = (tt8Bit)TM_IP_DEF_MULTICAST_TTL;
        newSocketPtr->socIpTos = tm_context(tvIpDefTos);
        newSocketPtr->socOptions = tm_context(tvSocDefOptions);
/* If we cannot block, make sure that the socket is non blocking */
        if (tvPendPostEnabled == TM_8BIT_ZERO)
        {
            newSocketPtr->socFlags = TM_SOCF_NONBLOCKING;
        }
        tm_context(tvNumberOpenSockets)++;
        errorCode = TM_ENOERROR;
        tm_call_lock_wait(&newSocketPtr->socLockEntry);
    }
    else
    {
        errorCode = TM_EMFILE;
        newSocketPtr = (ttSocketEntryPtr)0;
    }
    tm_call_unlock(&tm_context(tvSocketOpenLock));
socketAllocateFinish:    
    *errorCodePtr = errorCode;
    return (newSocketPtr);
}

/*
 * We are either closing a pending connection socket, or a user socket.
 * Decrese the number of open sockets.
 */
void tfSocketDecreaseOpenSockets (void)
{
/* LOCK the tvNumberOpenSockets variable */
    tm_call_lock_wait(&tm_context(tvSocketOpenLock));
    tm_context(tvNumberOpenSockets)--;
/* UNLOCK number of open sockets lock */
    tm_call_unlock(&tm_context(tvSocketOpenLock));
    return;
}

/* 
 * Insert a locked socket entry into the tree or
 * if there is a local IP address conflict and REUSEADDDR is allowed,
 * Insert into the list of reuseaddr sockets
 * On success, check out the socket (for tree ownership). 
 */
int tfSocketTreeInsert( ttSocketEntryPtr socketPtr,
                        tt16Bit          flag )
{
    tt32Bit             protocol;
    tt32Bit             portTemp;
    ttSocketEntryPtr    reuseAddrSocketPtr;
#ifdef TM_USE_REUSEADDR_LIST
    ttSocketEntryPtr    nextReuseAddrSocketPtr;
#endif /* TM_USE_REUSEADDR_LIST */
    tt16Bit             coFlag;
    int                 retCode;

/*
 * The tree insertion
 *      1. must be either connectionless or connection-oriented,
 *         for TCP, or non flavored for non TCP.
 * and  2. cannot be both connectionless and
 *         connection-oriented.
 * and  3. cannot have already taken place.
 */
/* Save the connection oriented, or connection-less flag */
    coFlag = (tt16Bit)(flag & TM_SOC_TREE_ALL_FLAG);
    tm_assert(
     tfSocketTreeInsert,
     (    (   (    tm_16bit_one_bit_set(coFlag, TM_SOC_TREE_ALL_FLAG)
                && (((int)socketPtr->socProtocolNumber) == IPPROTO_TCP))
           || (    (coFlag == TM_16BIT_ZERO) 
                && ((int)socketPtr->socProtocolNumber != IPPROTO_TCP) ) )
       && (!tm_16bit_all_bits_set(coFlag, TM_SOC_TREE_ALL_FLAG))
       && tm_16bit_bits_not_set(socketPtr->socFlags, TM_SOCF_IN_TREE)) );

/*    
 * Its neccessary for the protocol and port number to be 32-bit values,
 * in order for some DOS real mode compilers to work correctly
 */
    protocol = socketPtr->socProtocolNumber;
    portTemp = socketPtr->socOurLayer4Port;
    socketPtr->socRedBlackKey = ( (protocol << 24) | portTemp);

/* LOCK the root, if not already locked */
    if (tm_16bit_bits_not_set(flag, TM_SOC_TREE_LOCKED_FLAG))
    {
        tm_lock_wait(&tm_context(tvSocketRootLock));
    }
/* Save the connection oriented, or connection-less flag */
    socketPtr->socCoFlags = coFlag;
    retCode = TM_SOC_RB_OKAY; /* assume success */
    reuseAddrSocketPtr = tfSocketRbInsert(&tm_context(tvSocketTableRootPtr),
                                          socketPtr);
    if (reuseAddrSocketPtr != (ttSocketEntryPtr)0)
    {
#ifdef TM_USE_REUSEADDR_LIST
/* If there is an inserted socket at the local port number already */
        if (    tm_16bit_one_bit_set( flag & reuseAddrSocketPtr->socOptions,
                                      SO_REUSEADDR ) )
        {
/*
 * If we allow reuse of address, insert our socket in the queue of reuse
 * address socket entries. Make sure nobody else uses the same local
 * IP address.
 */
            nextReuseAddrSocketPtr = reuseAddrSocketPtr;
            do
            {
/* Check that there is no socket with the same local IP address in the tree */
                if (tm_ip_match(nextReuseAddrSocketPtr->socOurIfIpAddress,
                                socketPtr->socOurIfIpAddress))
                {
/* Socket with the same local IP address. Cannot insert this one. */
                    retCode = TM_SOC_RB_ALREADY;
                    break;
                }
                nextReuseAddrSocketPtr =
                                  nextReuseAddrSocketPtr->socReuseAddrNextPtr;
            } while (nextReuseAddrSocketPtr != (ttSocketEntryPtr)0);
/* No socket with the same IP address in the tree */
            if (retCode == TM_SOC_RB_OKAY)
            {
/* Insert socket in the reuseaddr list */
                nextReuseAddrSocketPtr =
                                    reuseAddrSocketPtr->socReuseAddrNextPtr;
                socketPtr->socReuseAddrNextPtr = nextReuseAddrSocketPtr;
                socketPtr->socReuseAddrPrevPtr = reuseAddrSocketPtr;
                reuseAddrSocketPtr->socReuseAddrNextPtr = socketPtr;
                if (nextReuseAddrSocketPtr != (ttSocketEntryPtr)0)
                {
                    nextReuseAddrSocketPtr->socReuseAddrPrevPtr =
                                                               socketPtr;
                }
/* Entry is a reuse address list */
                socketPtr->socFlags |= TM_SOCF_REUSEADDR_LIST;
            }
        }
        else
#endif /* TM_USE_REUSEADDR_LIST */
        {
            retCode = TM_SOC_RB_ALREADY;
        }
    }
    if (retCode == TM_SOC_RB_OKAY)
    {
        tm_socket_checkout(socketPtr);
/* Entry is inserted in the tree */
        socketPtr->socFlags |= TM_SOCF_IN_TREE;
#ifdef TM_SNMP_CACHE
        tfSnmpdCacheInsertSocket(socketPtr);
#endif /* TM_SNMP_CACHE */
    }
    if ( tm_16bit_bits_not_set( flag,   TM_SOC_TREE_LOCKED_FLAG
                                      | TM_SOC_TREE_KEEP_LOCK_FLAG ) )
    {
/* UNLOCK the root, if locked in this routine. */
        tm_unlock(&tm_context(tvSocketRootLock));
    }
    return(retCode);
}

int tfSocketTreeReInsert( ttSocketEntryPtr socketPtr,
                          ttIpAddress      localIpAddress,
                          ttIpPort         localPortNumber,
                          ttIpAddress      remoteIpAddress,
                          ttIpPort         remotePortNumber,
                          tt16Bit          flag )
{
    int              reInsert;
    int              retCode;
    ttIpAddress      savLocalIpAddress;
    ttIpAddress      savRemoteIpAddress;
    ttIpPort         savLocalPortNumber;
    ttIpPort         savRemotePortNumber;
    tt16Bit          savCoFlag;
    tt16Bit          coFlag;

/* tfSocketTreeDelete will lock the tree, and keep it locked */
    reInsert = tfSocketTreeDelete(socketPtr, TM_SOC_TREE_KEEP_LOCK_FLAG);
    socketPtr->socReuseAddrPrevPtr = TM_SOCKET_ENTRY_NULL_PTR; 
    socketPtr->socReuseAddrNextPtr = TM_SOCKET_ENTRY_NULL_PTR; 

    flag = (tt16Bit)(flag | TM_SOC_TREE_LOCKED_FLAG);
    coFlag = (tt16Bit)(flag & TM_SOC_TREE_ALL_FLAG);
/*
 * Save old values, in case insertion fails, and we need to re-insert
 * at previous location.
 */
    tm_ip_copy(socketPtr->socOurIfIpAddress, savLocalIpAddress);
    savLocalPortNumber = socketPtr->socOurLayer4Port;
    savCoFlag = socketPtr->socCoFlags;
/*  
 * if (coFlag != TM_16BIT_ZERO)
 * Only need to save these if coFlag is non zero, but do so in all cases
 * to prevent compiler warnings 
 */
    {
        tm_ip_copy(socketPtr->socPeerIpAddress, savRemoteIpAddress);
        savRemotePortNumber = socketPtr->socPeerLayer4Port;
    }
/* New values for new location */
    tm_ip_copy(localIpAddress, socketPtr->socOurIfIpAddress);
    socketPtr->socOurLayer4Port = localPortNumber;
    if (coFlag != TM_16BIT_ZERO)
    {
/* Peer parameters are meaningful */
        tm_ip_copy(remoteIpAddress, socketPtr->socPeerIpAddress);
        socketPtr->socPeerLayer4Port = remotePortNumber;
    }
/* Try and insert at new location */
    retCode = tfSocketTreeInsert(socketPtr, flag);
    if (retCode != TM_SOC_RB_OKAY)
    {
/* If we failed, restore values */
        tm_ip_copy(savLocalIpAddress, socketPtr->socOurIfIpAddress);
        socketPtr->socOurLayer4Port = savLocalPortNumber;
        if (coFlag != TM_16BIT_ZERO)
        {
/* Peer parameters were changed */
            tm_ip_copy(savRemoteIpAddress, socketPtr->socPeerIpAddress);
            socketPtr->socPeerLayer4Port = savRemotePortNumber;
        }
        if (reInsert == TM_SOC_RB_OKAY) 
        {
/* Re-insert in the tree at the previous position */
            flag = (tt16Bit)
                        (   savCoFlag
                          | TM_SOC_TREE_LOCKED_FLAG
                          | (tt16Bit)
                               (socketPtr->socOptions & SO_REUSEADDR) );
            (void)tfSocketTreeInsert(socketPtr, flag);
        }
    }
/* UNLOCK the root */
    tm_call_unlock(&tm_context(tvSocketRootLock));
    return (retCode);
}

/* 
 * Lookup a socket entry by port number
 * Returned it locked and checked out.
 */
ttSocketEntryPtr tfSocketLookup( tt8Bit      protocol,
                                 ttIpAddress localIpAddress,
                                 ttIpPort    localPortNumber,
                                 ttIpAddress remoteIpAddress,
                                 ttIpPort    remotePortNumber,
                                 tt16Bit     flag )
{
    ttSocketEntryPtr socketRootPtr;
    ttSocketEntryPtr socketPtr;
    ttSocketEntryPtr reuseAddrSocketPtr;
    tt32Bit          redBlackKey;
    tt32Bit          protocolTemp;
    tt32Bit          portTemp;
    tt16Bit          coFlag;
    tt8Bit           wildPortTry;
    
/*
 * Its neccessary for the protocol and port numbers to be 32-bit values
 * (hence the temporary variables) for some DOS real mode compilers
 * to work correctly
 */

    protocolTemp = protocol;
    portTemp = localPortNumber;

    redBlackKey = ((protocolTemp << 24) | portTemp);
    
    reuseAddrSocketPtr = TM_SOCKET_ENTRY_NULL_PTR;

#ifdef TM_ERROR_CHECKING
    if ( tm_16bit_one_bit_set(flag, TM_SOC_TREE_ALL_FLAG) )
    {
/*
 * Connection-oriented, connection less tree search, currently only TCP 
 * is supported 
 */
        tm_assert(tfSocketLookup, (((int) protocol) == IPPROTO_TCP));
    }
#endif /* TM_ERROR_CHECKING */

/* Assume failure */
    socketPtr = (ttSocketEntryPtr)0;

/* LOCK the root */
    tm_lock_wait(&tm_context(tvSocketRootLock));
#ifndef TM_OPTIMIZE_SPEED
    socketRootPtr = tm_context(tvSocketTableRootPtr);
#endif /* !TM_OPTIMIZE_SPEED */
    do
    {
        wildPortTry = TM_8BIT_ZERO;
#ifdef TM_OPTIMIZE_SPEED
        socketRootPtr = tm_context(tvSocketTableRootPtr);
#endif /* TM_OPTIMIZE_SPEED */
        coFlag = (tt16Bit)(flag & TM_SOC_TREE_ALL_FLAG);
        do
        {
            reuseAddrSocketPtr = tm_socket_rb_lookup(socketRootPtr,
                                                     redBlackKey,
                                                     remoteIpAddress,
                                                     remotePortNumber,
                                                     coFlag);
            if (reuseAddrSocketPtr != TM_SOCKET_ENTRY_NULL_PTR)
            {
/* We found a match on the port */
#ifdef TM_USE_REUSEADDR_LIST
/* Try and find a matched socket for localIpAddress */
                while (reuseAddrSocketPtr != TM_SOCKET_ENTRY_NULL_PTR)
                {
#endif /* TM_USE_REUSEADDR_LIST */
                    if (tm_ip_match( reuseAddrSocketPtr->socOurIfIpAddress,
                                     localIpAddress) )
                    {
/* Found it in the list of reuse address sockets */
                        socketPtr = reuseAddrSocketPtr;
#ifdef TM_USE_REUSEADDR_LIST
                        break;
#endif /* TM_USE_REUSEADDR_LIST */
                    }
/*
 * If we are not looking for an exact match.
 */
                    else if ( tm_16bit_bits_not_set(
                                    flag, TM_SOC_TREE_EXACT_MATCH) )
                    {
                        if ( tm_ip_zero(
                                    reuseAddrSocketPtr->socOurIfIpAddress) )
                        {
/* 
 * Use socket with zero source IP address as a default in case we do not 
 * find a better match (i.e. exact match).
 */
                            socketPtr = reuseAddrSocketPtr;
                        }
                        else if (    
#ifdef TM_USE_REUSEADDR_LIST
                                (socketPtr == TM_SOCKET_ENTRY_NULL_PTR) && 
#endif /* TM_USE_REUSEADDR_LIST */
                                (reuseAddrSocketPtr->socCoFlags 
                                                           == TM_16BIT_ZERO)
                             && (tm_16bit_bits_not_set(
                                                reuseAddrSocketPtr->socFlags,
                                                TM_SOCF_CONNECTED )) )
                        {
/* 
 * Use non connected socket as next best default in case we do not find a 
 * better match (i.e. exact match, or zero source IP address) (non connection 
 * oriented sockets only).
 */
                            socketPtr = reuseAddrSocketPtr;
                        }
                    }
#ifdef TM_USE_REUSEADDR_LIST
                    reuseAddrSocketPtr =
                            reuseAddrSocketPtr->socReuseAddrNextPtr;
                }
#endif /* TM_USE_REUSEADDR_LIST */
            }
            if (socketPtr != (ttSocketEntryPtr)0)
            {
                tm_lock_wait(&socketPtr->socLockEntry);
/*
 * Check out the socket, in case socket need to be unlocked/locked.
 * (Receiving thread owns the socket.)
 */
                tm_socket_checkout(socketPtr);
/* 
 * Exit inner loop (coFlag == TM_16BIT_ZERO), and outer loop (socketPtr != 0 
 * and wildPortTry == 0) 
 */
                coFlag = TM_16BIT_ZERO;
            }
            else
            {
                if (coFlag == TM_SOC_TREE_ALL_FLAG)
                {
/* Try connection-less search */
                    tm_ip_copy(TM_IP_ZERO, remoteIpAddress);
                    remotePortNumber = TM_PORT_ZERO;
                    coFlag = TM_SOC_TREE_CL_FLAG;
                }
                else
                {
/* Exit inner loop (coFlag == TM_16BIT_ZERO) */
                    coFlag = TM_16BIT_ZERO;
                }
            }
        } while (coFlag == TM_SOC_TREE_CL_FLAG);
        if (    (socketPtr == TM_SOCKET_ENTRY_NULL_PTR) 
             && tm_16bit_one_bit_set(flag, TM_SOC_TREE_CL_FLAG)
             && (portTemp != TM_WILD_PORT) )
/*
 * Socket not found. Check for wild port listener, but only with a
 * connection-less tree search.
 */
        {
/* Connection-less tree search */
            flag = (tt16Bit) (flag & ~TM_SOC_TREE_CO_FLAG);
            portTemp = TM_WILD_PORT; /* 32-bit */
            redBlackKey = ((protocolTemp << 24) | portTemp);
    
            wildPortTry = TM_8BIT_YES;
        }
    } while (wildPortTry != TM_8BIT_ZERO);
/* UNLOCK the root */
    tm_unlock(&tm_context(tvSocketRootLock));
/* Return LOCKED and checked out socket */
    return (socketPtr);
}


/* 
 * Delete a socket entry from the tree or from the list of reuse addresses.
 * Parameter socketPtr has been locked and checked out prior to the call
 */
int tfSocketTreeDelete ( ttSocketEntryPtr socketPtr, int flag )
{
#ifdef TM_USE_REUSEADDR_LIST
    ttSocketEntryPtr    reuseAddrSocketPtr;
    ttSocketEntryPtr    prevReuseAddrSocketPtr;
    ttSocketEntryPtr    nextReuseAddrSocketPtr;
#endif /* TM_USE_REUSEADDR_LIST */
    int                 retCode;

    if (tm_16bit_bits_not_set(flag, TM_SOC_TREE_LOCKED_FLAG))
    {
/* Unlock socket entry to prevent dead lock with socketrootlock */
        tm_call_unlock(&socketPtr->socLockEntry);
/* LOCK the root */
        tm_call_lock_wait(&tm_context(tvSocketRootLock));
/* Relock the socket entry */
        tm_call_lock_wait(&socketPtr->socLockEntry);
    }
    if (tm_16bit_one_bit_set(socketPtr->socFlags, TM_SOCF_IN_TREE))
    {
#ifdef TM_USE_REUSEADDR_LIST
        if ( tm_16bit_bits_not_set( socketPtr->socFlags,
                                    TM_SOCF_REUSEADDR_LIST ) )
        {
/*
 * If our socket entry is in the tree remove it. If the list of socket entries
 * sharing the same local IP address is non empty, insert the first entry
 * in the tree
 */
            reuseAddrSocketPtr = socketPtr->socReuseAddrNextPtr;
            tfSocketRbDelete( &tm_context(tvSocketTableRootPtr),
                              socketPtr );
            if (reuseAddrSocketPtr != TM_SOCKET_ENTRY_NULL_PTR)
            {
                reuseAddrSocketPtr->socFlags &= ~TM_SOCF_REUSEADDR_LIST;

                (void)tfSocketRbInsert(&tm_context(tvSocketTableRootPtr),
                                       reuseAddrSocketPtr);
            }
        }
        else
        {
/*
 * If entry is in the list of reuse address entries, remove it from that
 * list.
 */
            prevReuseAddrSocketPtr = socketPtr->socReuseAddrPrevPtr;
            nextReuseAddrSocketPtr = socketPtr->socReuseAddrNextPtr;
#ifdef TM_ERROR_CHECKING
            if (prevReuseAddrSocketPtr == (ttSocketEntryPtr)0)
            {
                tfKernelError("tfSocketTreeDelete",
                              "Corrupted reuseaddress list");
            }
            else
#endif /* TM_ERROR_CHECKING */
            {
                prevReuseAddrSocketPtr->socReuseAddrNextPtr =
                    nextReuseAddrSocketPtr;
            }
            if (nextReuseAddrSocketPtr != (ttSocketEntryPtr)0)
            {
                nextReuseAddrSocketPtr->socReuseAddrPrevPtr =
                    prevReuseAddrSocketPtr;
            }
        }
        socketPtr->socFlags &= ~(TM_SOCF_IN_TREE|TM_SOCF_REUSEADDR_LIST);
#else /* !TM_USE_REUSEADDR_LIST */
        tfSocketRbDelete( &tm_context(tvSocketTableRootPtr),
                          socketPtr );
        socketPtr->socFlags &= ~(TM_SOCF_IN_TREE);
#endif /* TM_USE_REUSEADDR_LIST */
        retCode = TM_SOC_RB_OKAY; /* removed from the tree */
#ifdef TM_SNMP_CACHE
        if (socketPtr->socPrevCachePtr != (ttSocketEntryPtr)0)
        {
            tfSnmpdCacheDeleteSocket(socketPtr);
        }
#endif /* TM_SNMP_CACHE */
    }
    else
    {
        retCode = TM_SOC_RB_NOT_FOUND; /* not in the tree */
    }
    if (retCode == TM_SOC_RB_OKAY)
    {
        socketPtr->socOwnerCount--;
    }
    if ( tm_16bit_bits_not_set(flag,   TM_SOC_TREE_LOCKED_FLAG
                                     | TM_SOC_TREE_KEEP_LOCK_FLAG ) )
    {
/*
 * UNLOCK the root, if either tree was not locked prior to calling
 * this routine, or if caller does not want the tree to be kept locked upon
 * return.
 */
        tm_call_unlock(&tm_context(tvSocketRootLock));
    }
    return(retCode);
}

/*
 * The following are the primitive functions for access into
 * the red-black tree
 * They are left as primitives so the user can opt to remove them
 * by undefing TM_OPTIMIZE_SPEED
 */

#ifdef TM_OPTIMIZE_SPEED

/*
 * Lookup a socket in the red-black tree
 * This works for user sockets ONLY!
 * We pass in the root of red black tree
 */
ttSocketEntryPtr tfSocketRbLookup( ttSocketEntryPtrPtr socketRootPtrPtr,
                                   tt32Bit             redBlackKey,
                                   ttIpAddress         remoteIpAddress,
                                   ttIpPort            remotePortNumber,
                                   tt16Bit             flag )
{
    ttSocketEntryPtr socketPtr;
    ttSocketEntryPtr retSocketPtr;
    int              subTreeSearch;
    int              retCode;

    retSocketPtr = TM_SOCKET_ENTRY_NULL_PTR;
    socketPtr = *socketRootPtrPtr;
    *socketRootPtrPtr = TM_SOCKET_ENTRY_NULL_PTR;
    subTreeSearch = 0;
/* We passed in the root socket and search from there */
/*
 * First search using only the red black key, to find the head
 * of the subtree where we will search using all parameters.
 */
    while (socketPtr != TM_SOCKET_ENTRY_NULL_PTR)
    {
        if (socketPtr->socRedBlackKey == redBlackKey)
        {
/* local IP port, and protocol match */
            if (    (flag == TM_16BIT_ZERO)
                 || (    (flag == TM_SOC_TREE_CL_FLAG)
                      && (socketPtr->socCoFlags == TM_SOC_TREE_CL_FLAG) ) )
            {
/* 
 * Non TCP tree search or
 * TCP Connection-less search only, with a connection-less match. Done. 
 * (break below, and subTreeSearch == 0).
 */
                retSocketPtr = socketPtr;
            }
            else
            {
/*
 * TCP Connection-oriented search, and/or TCP connection-less search. Head
 * of the sub tree search.
 */
                subTreeSearch = 1;
                *socketRootPtrPtr = socketPtr;
            }
/* Exit while loop */
            break;
        }
        else
        {
            if (socketPtr->socRedBlackKey < redBlackKey)
            {
/* If we are less, then the socket must be to the right */
                socketPtr = socketPtr->socRbRightSocketPtr;
            }
            else
            {
/* We are greater, then the socket must be to the left */
                socketPtr = socketPtr->socRbLeftSocketPtr;
            }
        }
    }

    if (subTreeSearch != 0)
    {
/* 
 * TCP search: 
 * Found one local IP port/protocol match. Head of our new search 
 */
        retCode = TM_STRCMP_EQUAL; /* For compiler warning */
        do
        {
#ifdef TM_LINT
LINT_NULL_PTR_BEGIN(socketPtr)
#endif/*TM_LINT*/
            if (socketPtr->socRedBlackKey == redBlackKey)
/* local IP port, and protocol match */
            {
                if (    socketPtr->socPeerLayer4Port
                     == remotePortNumber )
                {
/* Local IP, and peer IP ports match */
                    if (socketPtr->socPeerIpAddress == remoteIpAddress)
                    {
/* We found it!, so exit */
                        retSocketPtr = socketPtr;
                        break;
                    }
                    else
                    {
                        if (   socketPtr->socPeerIpAddress
                             < remoteIpAddress )
                        {
                            retCode = TM_STRCMP_LESS;
                        }
                        else
                        {
                            retCode = TM_STRCMP_GREATER;
                        }
                    }
                }
                else
                {
                    if (    socketPtr->socPeerLayer4Port
                          < remotePortNumber )
                    {
                        retCode = TM_STRCMP_LESS;
                    }
                    else
                    {
                        retCode = TM_STRCMP_GREATER;
                    }
                }
            }
            else
            {
/* We are less */
                if (socketPtr->socRedBlackKey < redBlackKey)
                {
                    retCode = TM_STRCMP_LESS;
                }
                else
                {
/* We are greater */
                    retCode = TM_STRCMP_GREATER;
                }
            }
            if (retCode == TM_STRCMP_LESS)
            {
/* If we are less, then the socket must be to the right */
                socketPtr = socketPtr->socRbRightSocketPtr;
            }
            else
            {
/* We are greater, then the socket must be to the left */
                socketPtr = socketPtr->socRbLeftSocketPtr;
#ifdef TM_LINT
LINT_NULL_PTR_END(socketPtr)
#endif/*TM_LINT*/
            }
        }
        while (socketPtr != TM_SOCKET_ENTRY_NULL_PTR);
    }
    return retSocketPtr;
}

/*
 * Transform two socket entries by performing a rotate left
 */
void tfSocketRbLeftRotate ( ttSocketEntryPtrPtr socketRootPtr,
                            ttSocketEntryPtr    socketPtr )
{
    ttSocketEntryPtr tempSocketEntryPtr;

/* Since we are rotating left we need this entry and its right entry */
    tempSocketEntryPtr = socketPtr->socRbRightSocketPtr;
/* turn tempSocketEntry's left subtree into socketEntry's right subtree */
    socketPtr->socRbRightSocketPtr =
                                       tempSocketEntryPtr->socRbLeftSocketPtr;
    if (tempSocketEntryPtr->socRbLeftSocketPtr != TM_SOCKET_ENTRY_NULL_PTR)
    {
        tempSocketEntryPtr->socRbLeftSocketPtr->socRbParentSocketPtr =
                                                            socketPtr;
    }
/* Link socketEntry's parent to tempSocketEntry */
    tempSocketEntryPtr->socRbParentSocketPtr =
                                        socketPtr->socRbParentSocketPtr;
    if (socketPtr->socRbParentSocketPtr == TM_SOCKET_ENTRY_NULL_PTR)
    {
        *socketRootPtr = tempSocketEntryPtr;
    }
    else
    {
        if(socketPtr == socketPtr->socRbParentSocketPtr->
                                                          socRbLeftSocketPtr)
        {
            socketPtr->socRbParentSocketPtr->socRbLeftSocketPtr =
                                                         tempSocketEntryPtr;
        }
        else
        {
            socketPtr->socRbParentSocketPtr->socRbRightSocketPtr =
                                                         tempSocketEntryPtr;
        }
    }
/* Put socketEntry to tempSocketEntry's left */
    tempSocketEntryPtr->socRbLeftSocketPtr = socketPtr;
    socketPtr->socRbParentSocketPtr = tempSocketEntryPtr;
}

/*
 * Transform two socket entries by performing a rotate right
 */
void tfSocketRbRightRotate ( ttSocketEntryPtrPtr socketRootPtr,
                             ttSocketEntryPtr    socketPtr )
{
    ttSocketEntryPtr tempSocketEntryPtr;

/* Since we are rotating right we need this entry and its left entry */
    tempSocketEntryPtr = socketPtr->socRbLeftSocketPtr;
/* turn tempSocketEntry's right subtree into socketEntry's left subtree */
    socketPtr->socRbLeftSocketPtr =
                                      tempSocketEntryPtr->socRbRightSocketPtr;
    if (tempSocketEntryPtr->socRbRightSocketPtr != TM_SOCKET_ENTRY_NULL_PTR)
    {
        tempSocketEntryPtr->socRbRightSocketPtr->socRbParentSocketPtr =
                                                            socketPtr;
    }
/* Link socketEntry's parent to tempSocketEntry */
    tempSocketEntryPtr->socRbParentSocketPtr =
                                        socketPtr->socRbParentSocketPtr;
    if (socketPtr->socRbParentSocketPtr == TM_SOCKET_ENTRY_NULL_PTR)
    {
        *socketRootPtr = tempSocketEntryPtr;
    }
    else
    {
        if(    socketPtr
            == socketPtr->socRbParentSocketPtr->socRbRightSocketPtr)
        {
            socketPtr->socRbParentSocketPtr->socRbRightSocketPtr =
                                                        tempSocketEntryPtr;
        }
        else
        {
            socketPtr->socRbParentSocketPtr->socRbLeftSocketPtr =
                                                        tempSocketEntryPtr;
        }
    }
/* Put socketEntry to tempSocketEntry's Right */
    tempSocketEntryPtr->socRbRightSocketPtr = socketPtr;
    socketPtr->socRbParentSocketPtr = tempSocketEntryPtr;
}



/*
 * Insert a socket entry into the red-black tree
 */
ttSocketEntryPtr tfSocketRbInsert ( ttSocketEntryPtrPtr socketRootPtr,
                                    ttSocketEntryPtr    socketPtr )
{
    ttSocketEntryPtr tempSocketPtr;
    ttSocketEntryPtr grandParentSocketPtr;
    ttSocketEntryPtr retSocketPtr;
    tt32Bit          redBlackKey;
    tt16Bit          treeTypeFlag;
    int              errorCode;
    int              retCode;
    
    errorCode = TM_SOC_RB_OKAY;

/* BUG ID 11-632: initialize left and right child pointers to NULL */
    socketPtr->socRbLeftSocketPtr = TM_SOCKET_ENTRY_NULL_PTR;
    socketPtr->socRbRightSocketPtr = TM_SOCKET_ENTRY_NULL_PTR;
    socketPtr->socRbParentSocketPtr = TM_SOCKET_ENTRY_NULL_PTR;

    retSocketPtr = (ttSocketEntryPtr)0;
    tempSocketPtr = *socketRootPtr;
    redBlackKey = socketPtr->socRedBlackKey;
    treeTypeFlag = socketPtr->socCoFlags;
    while (tempSocketPtr != TM_SOCKET_ENTRY_NULL_PTR)
    {
/*
 * Compare socketPtr, with tempSocketPtr:
 * retCode ==
 * . TM_STRCMP_EQUAL
 *       tempSocketPtr and socketPtr are equal
 * . TM_STRCMP_LESS
 *       tempSocketPtr is less than socketPtr
 * . TM_STRCMP_GREATER
 *       tempSocketPtr is greater than socketPtr
 */
/* Assume failure */
        retCode = TM_STRCMP_EQUAL;
        if ( tempSocketPtr->socRedBlackKey < redBlackKey )
        {
            retCode = TM_STRCMP_LESS;
        }
        else
        {
            if ( tempSocketPtr->socRedBlackKey > redBlackKey )
            {
                retCode = TM_STRCMP_GREATER;
            }
            else
            {
/* Local ports, and protocol match */
                if (treeTypeFlag != TM_16BIT_ZERO)
/* TCP tree search (either connection-less, connection-oriented or both) */
                {
                    if (   tempSocketPtr->socPeerLayer4Port
                         < socketPtr->socPeerLayer4Port)
                    {
                        retCode = TM_STRCMP_LESS;
                    }
                    else
                    {
                        if (   tempSocketPtr->socPeerLayer4Port
                             > socketPtr->socPeerLayer4Port )
                        {
                            retCode = TM_STRCMP_GREATER;
                        }
                        else
/* Protocol, Local Ports and Peer IP ports match */
                        {
                            if (   tempSocketPtr->socPeerIpAddress
                                 < socketPtr->socPeerIpAddress )
                            {
                                retCode = TM_STRCMP_LESS;
                            }
                            else
                            {
                                if (   tempSocketPtr->socPeerIpAddress
                                     > socketPtr->socPeerIpAddress )
                                {
                                    retCode = TM_STRCMP_GREATER;
                                }
                            }
                        }
                    }
                }
            }
        }
        if (retCode == TM_STRCMP_EQUAL)
        {
/* Already Exists and it should not! */
            errorCode = TM_SOC_RB_ALREADY;
            retSocketPtr = tempSocketPtr;
            break;
        }
        if (retCode == TM_STRCMP_LESS)
        {
/* If we are less, then the socket must go to the right */
            if (tempSocketPtr->socRbRightSocketPtr ==
                                                     TM_SOCKET_ENTRY_NULL_PTR)
            {
                tempSocketPtr->socRbRightSocketPtr = socketPtr;
                socketPtr->socRbParentSocketPtr = tempSocketPtr;
/* It is inserted so lets get out of the loop */
                break;
            }
            else
            {
/* Continue to look down the tree */
                tempSocketPtr = tempSocketPtr->socRbRightSocketPtr;
            }
        }
        else
        {
/* We are greater, then the socket must go to the left */
            if (tempSocketPtr->socRbLeftSocketPtr ==
                                                     TM_SOCKET_ENTRY_NULL_PTR)
            {
                tempSocketPtr->socRbLeftSocketPtr = socketPtr;
                socketPtr->socRbParentSocketPtr = tempSocketPtr;
/* It is inserted so lets get out of the loop */
                break;
            }
            else
            {
/* Continue to look down the tree */
                tempSocketPtr = tempSocketPtr->socRbLeftSocketPtr;
            }
        }
    }
    if (errorCode == TM_SOC_RB_OKAY)
    {
        if (tempSocketPtr == TM_SOCKET_ENTRY_NULL_PTR)
        {
/* Empty Tree */
            *socketRootPtr = socketPtr;
        }
        socketPtr->socRbTreeColor = TM_RB_RED;
        while(socketPtr != *socketRootPtr)
        {
            if (socketPtr->socRbParentSocketPtr->socRbTreeColor ==
                                                                  TM_RB_BLACK)
            {
/* This Entry now has Red-Black Qualities */
                break;
            }    
            grandParentSocketPtr = socketPtr->socRbParentSocketPtr->
                                                     socRbParentSocketPtr;
            
            if (grandParentSocketPtr == TM_SOCKET_ENTRY_NULL_PTR)
            {
                break;
            }
            
            if (socketPtr->socRbParentSocketPtr ==
                                  grandParentSocketPtr->socRbLeftSocketPtr)
            {
                tempSocketPtr =
                                   grandParentSocketPtr->socRbRightSocketPtr;
                if  (    (tempSocketPtr != TM_SOCKET_ENTRY_NULL_PTR)
                      && (tempSocketPtr->socRbTreeColor == TM_RB_RED) )
                {
                    socketPtr->socRbParentSocketPtr->socRbTreeColor=
                                                                  TM_RB_BLACK;
                    tempSocketPtr->socRbTreeColor = TM_RB_BLACK;
                    grandParentSocketPtr->socRbTreeColor = TM_RB_RED;
                    socketPtr = grandParentSocketPtr;
                }
                else
                {
                    if (socketPtr == socketPtr->
                                    socRbParentSocketPtr->socRbRightSocketPtr)
                    {
                        socketPtr = socketPtr->socRbParentSocketPtr;
/* Rotate left */
                        tfSocketRbLeftRotate(socketRootPtr,socketPtr);
                    }
                    socketPtr->socRbParentSocketPtr->socRbTreeColor =
                                                                TM_RB_BLACK;
                    socketPtr->socRbParentSocketPtr->
                             socRbParentSocketPtr->socRbTreeColor = TM_RB_RED;
/* Rotate Right */
                    tfSocketRbRightRotate(socketRootPtr, socketPtr->
                                  socRbParentSocketPtr->socRbParentSocketPtr);
                }
            }
            else
            {
                tempSocketPtr = grandParentSocketPtr->socRbLeftSocketPtr;
                if (    (tempSocketPtr != TM_SOCKET_ENTRY_NULL_PTR)
                     && (tempSocketPtr->socRbTreeColor == TM_RB_RED) )
                {
                    socketPtr->socRbParentSocketPtr->socRbTreeColor =
                                                                  TM_RB_BLACK;
                    tempSocketPtr->socRbTreeColor = TM_RB_BLACK;
                    grandParentSocketPtr->socRbTreeColor = TM_RB_RED;
                    socketPtr = grandParentSocketPtr;
                }
                else
                {
                    if (socketPtr == socketPtr->
                                     socRbParentSocketPtr->socRbLeftSocketPtr)
                    {
                        socketPtr = socketPtr->socRbParentSocketPtr;
/* Rotate Right */
                        tfSocketRbRightRotate(socketRootPtr,socketPtr);
                    }
                    socketPtr->socRbParentSocketPtr->socRbTreeColor =
                                                                  TM_RB_BLACK;
                    socketPtr->socRbParentSocketPtr->
                             socRbParentSocketPtr->socRbTreeColor = TM_RB_RED;
/* Rotate Left */
                    tfSocketRbLeftRotate(socketRootPtr, socketPtr->
                                  socRbParentSocketPtr->socRbParentSocketPtr);
                }
            }
        }
       (*socketRootPtr)->socRbTreeColor = TM_RB_BLACK;
    }
    return(retSocketPtr);
}

/*
 * Socket Entry Delete
 */
void tfSocketRbDelete ( ttSocketEntryPtrPtr socketRootPtr,
                        ttSocketEntryPtr    socketPtr )
{
    ttSocketEntryPtr wSocketEntryPtr;
    ttSocketEntryPtr ySocketEntryPtr;
    ttSocketEntryPtr xSocketEntryPtr;
    ttSocketEntry    nullSocketEntry;
    ttSocketEntry    newNullSocketEntry;
    tt8Bit           tempLeft;
    tt8Bit           tempRight;
    tt8Bit           isLeft;
    tt8Bit           yRbTreeColor;
    
    isLeft = 0;
    xSocketEntryPtr = TM_SOCKET_ENTRY_NULL_PTR;
    ySocketEntryPtr = TM_SOCKET_ENTRY_NULL_PTR;
    
/* ECR 03/06/01: redid entire delete algorithm */
/* If ( isSentinel(leftChild(node)) or isSentinel(rightChild(node)) ) */
    if ( (socketPtr->socRbLeftSocketPtr == TM_SOCKET_ENTRY_NULL_PTR)
         || (socketPtr->socRbRightSocketPtr == TM_SOCKET_ENTRY_NULL_PTR))
    {
/* { y = node } */
        ySocketEntryPtr = socketPtr;
    }
    else
    {
/* Else y = Tree_Successor(node) */
/* Neither child is NULL so search for the replacement */
        ySocketEntryPtr = socketPtr->socRbRightSocketPtr;
/* We want the minimum of the tree to the right */
        while (ySocketEntryPtr->socRbLeftSocketPtr !=
               TM_SOCKET_ENTRY_NULL_PTR)
        {
/* Go down the left side of this tree */
            ySocketEntryPtr = ySocketEntryPtr->socRbLeftSocketPtr;
        }
    }
    
/* x is y's only child */
/* If ( !isSentinel(leftChild(y)) ) */
    if (ySocketEntryPtr->socRbLeftSocketPtr != TM_SOCKET_ENTRY_NULL_PTR)
    {
/*  x = leftChild(y) */
        xSocketEntryPtr = ySocketEntryPtr->socRbLeftSocketPtr;
    }
    else
    {
/* Else x = rightChild(y) */
        xSocketEntryPtr = ySocketEntryPtr->socRbRightSocketPtr;
    }
    
/* remove y from the parent chain */
/* parent(x) = parent(y) */
    if (xSocketEntryPtr != TM_SOCKET_ENTRY_NULL_PTR)
    {
        if ((ySocketEntryPtr != socketPtr) &&
            (ySocketEntryPtr->socRbParentSocketPtr == socketPtr))
        {
/* SPECIAL CASE: if y != node and parent(y) == node, then parent(x) should
   be set to y, since y replaces parent(y) in this case */
            xSocketEntryPtr->socRbParentSocketPtr = ySocketEntryPtr;
        }
        else
        {
            xSocketEntryPtr->socRbParentSocketPtr =
                ySocketEntryPtr->socRbParentSocketPtr;
        }
    }
    else
    {
        if ((ySocketEntryPtr != socketPtr) &&
            (ySocketEntryPtr->socRbParentSocketPtr == socketPtr))
        {
/* SPECIAL CASE: if y != node and parent(y) == node, then parent(x) should
   be set to y, since y replaces parent(y) in this case */
            newNullSocketEntry.socRbParentSocketPtr = ySocketEntryPtr;
        }
        else
        {
            newNullSocketEntry.socRbParentSocketPtr =
                ySocketEntryPtr->socRbParentSocketPtr;
        }
    }
    
/* if (isSentinel(parent(y))) */
    if (ySocketEntryPtr->socRbParentSocketPtr == TM_SOCKET_ENTRY_NULL_PTR)
    {
/* { root(Tree) = x} */
        *socketRootPtr = xSocketEntryPtr;
    }
    else
    {
/*  If (y == leftChild(parent(y))) */
        if (ySocketEntryPtr->socRbParentSocketPtr->socRbLeftSocketPtr ==
            ySocketEntryPtr)
        {
/*      leftChild(parent(y)) = x */
            ySocketEntryPtr->socRbParentSocketPtr->socRbLeftSocketPtr =
                xSocketEntryPtr;
            isLeft = 1;
        }
        else
        {
/*  Else rightChild(parent(y)) = x */
            ySocketEntryPtr->socRbParentSocketPtr->socRbRightSocketPtr =
                xSocketEntryPtr;
        }
    }
    
    yRbTreeColor = ySocketEntryPtr->socRbTreeColor;
/* if (y != node) */
    if (ySocketEntryPtr != socketPtr)
    {
/*  key(node) = key(y) */
/*  delete node from the tree, and replace it with y */
        if (socketPtr->socRbParentSocketPtr != TM_SOCKET_ENTRY_NULL_PTR)
        {
            if (socketPtr->socRbParentSocketPtr->socRbLeftSocketPtr ==
                socketPtr)
            {
                socketPtr->socRbParentSocketPtr->socRbLeftSocketPtr =
                    ySocketEntryPtr;
            }
            else
            {
                socketPtr->socRbParentSocketPtr->socRbRightSocketPtr =
                    ySocketEntryPtr;
            }
        }
        else
        {
/* y becomes the new root of the tree */
            *socketRootPtr = ySocketEntryPtr;
        }
        
/* link y to the deleted node's parent and children */
        ySocketEntryPtr->socRbParentSocketPtr = 
            socketPtr->socRbParentSocketPtr;
        ySocketEntryPtr->socRbLeftSocketPtr =
            socketPtr->socRbLeftSocketPtr;
        if (ySocketEntryPtr->socRbLeftSocketPtr != TM_SOCKET_ENTRY_NULL_PTR)
        {
            ySocketEntryPtr->socRbLeftSocketPtr->socRbParentSocketPtr =
                ySocketEntryPtr;
        }
        ySocketEntryPtr->socRbRightSocketPtr =
            socketPtr->socRbRightSocketPtr;
        if (ySocketEntryPtr->socRbRightSocketPtr != TM_SOCKET_ENTRY_NULL_PTR)
        {
            ySocketEntryPtr->socRbRightSocketPtr->socRbParentSocketPtr =
                ySocketEntryPtr;
        }
        
/* give y the same color as the deleted node it replaces */
        ySocketEntryPtr->socRbTreeColor = socketPtr->socRbTreeColor;
    }
    
    if ( (*socketRootPtr != TM_SOCKET_ENTRY_NULL_PTR)
         && (yRbTreeColor == TM_RB_BLACK) )
    {
/* Fix up the tree */
        wSocketEntryPtr = TM_SOCKET_ENTRY_NULL_PTR;
        if (xSocketEntryPtr == TM_SOCKET_ENTRY_NULL_PTR)
        {
            xSocketEntryPtr = &newNullSocketEntry;
            newNullSocketEntry.socRbRightSocketPtr = 
                TM_SOCKET_ENTRY_NULL_PTR;
            newNullSocketEntry.socRbLeftSocketPtr = 
                TM_SOCKET_ENTRY_NULL_PTR;
            newNullSocketEntry.socRbTreeColor = TM_RB_BLACK;
        }
        
        while ( (xSocketEntryPtr != *socketRootPtr)
                && (xSocketEntryPtr->socRbTreeColor == TM_RB_BLACK) )
        {
            if ((xSocketEntryPtr
                 == xSocketEntryPtr->socRbParentSocketPtr->socRbLeftSocketPtr)
                || isLeft)
            {
/* We're a left child */
                isLeft = 0;
                wSocketEntryPtr = xSocketEntryPtr->
                    socRbParentSocketPtr->socRbRightSocketPtr;
                
                if (wSocketEntryPtr == TM_SOCKET_ENTRY_NULL_PTR)
                {
                    wSocketEntryPtr = &nullSocketEntry;
                    nullSocketEntry.socRbParentSocketPtr = 
                        xSocketEntryPtr->socRbParentSocketPtr;
                    nullSocketEntry.socRbRightSocketPtr = 
                        TM_SOCKET_ENTRY_NULL_PTR;
                    nullSocketEntry.socRbLeftSocketPtr = 
                        TM_SOCKET_ENTRY_NULL_PTR;
                    nullSocketEntry.socRbTreeColor = TM_RB_BLACK;
                }
                
/* CASE #1 - our sibling is red */       
                if (wSocketEntryPtr->socRbTreeColor == TM_RB_RED)
                {
                    wSocketEntryPtr->socRbTreeColor = TM_RB_BLACK;
                    xSocketEntryPtr->socRbParentSocketPtr->
                        socRbTreeColor = TM_RB_RED;
                    tfSocketRbLeftRotate(
                        socketRootPtr,
                        xSocketEntryPtr->socRbParentSocketPtr);
                    wSocketEntryPtr = xSocketEntryPtr->
                        socRbParentSocketPtr->socRbRightSocketPtr;
                    
                    if (wSocketEntryPtr == TM_SOCKET_ENTRY_NULL_PTR)
                    {
                        wSocketEntryPtr = &nullSocketEntry;
                        nullSocketEntry.socRbParentSocketPtr = 
                            xSocketEntryPtr->socRbParentSocketPtr;
                        nullSocketEntry.socRbTreeColor = TM_RB_BLACK;
                        nullSocketEntry.socRbRightSocketPtr =
                            TM_SOCKET_ENTRY_NULL_PTR;
                        nullSocketEntry.socRbLeftSocketPtr = 
                            TM_SOCKET_ENTRY_NULL_PTR;
                    }
                }

/* CASE #2 - our sibling is black and its children are black */
                
/* sentinel (NULL) nodes are always black */
                tempLeft = TM_RB_BLACK;
                tempRight = TM_RB_BLACK;
                if ( wSocketEntryPtr->socRbLeftSocketPtr
                     != TM_SOCKET_ENTRY_NULL_PTR )
                {
                    tempLeft = wSocketEntryPtr->socRbLeftSocketPtr->
                        socRbTreeColor;
                }
                if ( wSocketEntryPtr->socRbRightSocketPtr
                     != TM_SOCKET_ENTRY_NULL_PTR )
                {
                    tempRight = wSocketEntryPtr->socRbRightSocketPtr->
                        socRbTreeColor;
                }
                
                if ( ( tempLeft == TM_RB_BLACK )
                     && ( tempRight == TM_RB_BLACK ))
                {
                    wSocketEntryPtr->socRbTreeColor = TM_RB_RED;
                    
/* ECR 03/05/01: always want to traverse up the tree, even if this node has
   no children. */
                    xSocketEntryPtr = xSocketEntryPtr->socRbParentSocketPtr;
                }
                
/*
 * CASE #3 - our sibling is black, its left child is red and its right child
 * is black
 */
                else
                {
                    if (tempRight == TM_RB_BLACK)
                    {
                        wSocketEntryPtr->socRbLeftSocketPtr->
                            socRbTreeColor = TM_RB_BLACK;
                        wSocketEntryPtr->socRbTreeColor = TM_RB_RED;
                        tfSocketRbRightRotate(socketRootPtr,
                                              wSocketEntryPtr);
                        wSocketEntryPtr = xSocketEntryPtr->
                            socRbParentSocketPtr->socRbRightSocketPtr;
                        if ( wSocketEntryPtr
                             == TM_SOCKET_ENTRY_NULL_PTR )
                        {
                            wSocketEntryPtr = &nullSocketEntry;
                            nullSocketEntry.socRbParentSocketPtr = 
                                xSocketEntryPtr->socRbParentSocketPtr;
                            nullSocketEntry.socRbTreeColor = TM_RB_BLACK;
                            nullSocketEntry.socRbRightSocketPtr = 
                                TM_SOCKET_ENTRY_NULL_PTR;
                            nullSocketEntry.socRbLeftSocketPtr = 
                                TM_SOCKET_ENTRY_NULL_PTR;

                        }
                    }
                    
/* CASE #4 - our sibling is black and its right child is red */
/* ECR 03/05/01: fixed */
                    wSocketEntryPtr->socRbTreeColor =
                        xSocketEntryPtr->
                        socRbParentSocketPtr->socRbTreeColor;
                    xSocketEntryPtr->socRbParentSocketPtr->
                        socRbTreeColor = TM_RB_BLACK;
                    if ( wSocketEntryPtr->socRbRightSocketPtr
                         != TM_SOCKET_ENTRY_NULL_PTR )
                    {
                        wSocketEntryPtr->socRbRightSocketPtr->
                            socRbTreeColor = TM_RB_BLACK;
                    }
                    tfSocketRbLeftRotate(
                        socketRootPtr,
                        xSocketEntryPtr->socRbParentSocketPtr);
                    xSocketEntryPtr = *socketRootPtr;
                }
            }
            else
            {
/* We're a right child */
                wSocketEntryPtr = xSocketEntryPtr->
                    socRbParentSocketPtr->socRbLeftSocketPtr;
                
/* No sibling! */
                if (wSocketEntryPtr == TM_SOCKET_ENTRY_NULL_PTR)
                {
                    wSocketEntryPtr = &nullSocketEntry;
                    nullSocketEntry.socRbParentSocketPtr = 
                        xSocketEntryPtr->socRbParentSocketPtr;
                    nullSocketEntry.socRbRightSocketPtr = 
                            TM_SOCKET_ENTRY_NULL_PTR;
                    nullSocketEntry.socRbLeftSocketPtr = 
                            TM_SOCKET_ENTRY_NULL_PTR;
                    nullSocketEntry.socRbTreeColor = TM_RB_BLACK;
                }                    
                
/* CASE #1 - our sibling is red */       
                if (wSocketEntryPtr->socRbTreeColor == TM_RB_RED)
                {
                    wSocketEntryPtr->socRbTreeColor = TM_RB_BLACK;
                    xSocketEntryPtr->socRbParentSocketPtr->
                        socRbTreeColor = TM_RB_RED;
                    tfSocketRbRightRotate(
                        socketRootPtr,
                        xSocketEntryPtr->socRbParentSocketPtr);
                    wSocketEntryPtr = xSocketEntryPtr->
                        socRbParentSocketPtr->socRbLeftSocketPtr;
                    
                    if (wSocketEntryPtr == TM_SOCKET_ENTRY_NULL_PTR)
                    {
                        wSocketEntryPtr = &nullSocketEntry;
                        nullSocketEntry.socRbParentSocketPtr = 
                            xSocketEntryPtr->socRbParentSocketPtr;
                        nullSocketEntry.socRbTreeColor = TM_RB_BLACK;
                        nullSocketEntry.socRbRightSocketPtr = 
                            TM_SOCKET_ENTRY_NULL_PTR;
                        nullSocketEntry.socRbLeftSocketPtr = 
                            TM_SOCKET_ENTRY_NULL_PTR;
                    }
                }
                
/* CASE #2 - our sibling is black and its children are black */
/* ECR 03/05/01: sentinel (NULL) nodes are always black */
                tempLeft = TM_RB_BLACK;
                tempRight = TM_RB_BLACK;
                if ( wSocketEntryPtr->socRbLeftSocketPtr
                     != TM_SOCKET_ENTRY_NULL_PTR )
                {
                    tempLeft = wSocketEntryPtr->socRbLeftSocketPtr->
                        socRbTreeColor;
                }
                if ( wSocketEntryPtr->socRbRightSocketPtr
                     != TM_SOCKET_ENTRY_NULL_PTR )
                {
                    tempRight = wSocketEntryPtr->socRbRightSocketPtr->
                        socRbTreeColor;
                }
                
                if ( (tempRight == TM_RB_BLACK) && (tempLeft == TM_RB_BLACK) )
                {
                    xSocketEntryPtr = xSocketEntryPtr->
                        socRbParentSocketPtr;
                    wSocketEntryPtr->socRbTreeColor = TM_RB_RED;
                }
/*
 * CASE #3 - our sibling is black, its left child is red and its right child
 * is black
 */
                else
                {
                    if (tempLeft == TM_RB_BLACK )
                    {
                        wSocketEntryPtr->socRbRightSocketPtr->
                            socRbTreeColor = TM_RB_BLACK;
                        wSocketEntryPtr->socRbTreeColor = TM_RB_RED;
                        tfSocketRbLeftRotate(socketRootPtr,
                                             wSocketEntryPtr);
                        wSocketEntryPtr = xSocketEntryPtr->
                            socRbParentSocketPtr->socRbLeftSocketPtr;
                        if ( wSocketEntryPtr
                             == TM_SOCKET_ENTRY_NULL_PTR )
                        {
                            wSocketEntryPtr = &nullSocketEntry;
                            nullSocketEntry.socRbParentSocketPtr = 
                                xSocketEntryPtr->socRbParentSocketPtr;
                            nullSocketEntry.socRbTreeColor = TM_RB_BLACK;
                            nullSocketEntry.socRbRightSocketPtr = 
                                TM_SOCKET_ENTRY_NULL_PTR;
                            nullSocketEntry.socRbLeftSocketPtr = 
                                TM_SOCKET_ENTRY_NULL_PTR;

                        }                    
                    }
                    
/* CASE #4 - our sibling is black and its right child is red */
/* ECR 03/05/01: fixed */
                    wSocketEntryPtr->socRbTreeColor =
                        xSocketEntryPtr->
                        socRbParentSocketPtr->socRbTreeColor;
                    xSocketEntryPtr->socRbParentSocketPtr->
                        socRbTreeColor = TM_RB_BLACK;
                    if ( wSocketEntryPtr->socRbLeftSocketPtr
                         != TM_SOCKET_ENTRY_NULL_PTR )
                    {
                        wSocketEntryPtr->socRbLeftSocketPtr->
                            socRbTreeColor = TM_RB_BLACK;
                    }
                    tfSocketRbRightRotate(
                        socketRootPtr,
                        xSocketEntryPtr->socRbParentSocketPtr);
                    xSocketEntryPtr = *socketRootPtr;
                }
            }
        }
        
/* ECR 03/05/01: fixed */
        xSocketEntryPtr->socRbTreeColor = TM_RB_BLACK;
    }
    return;
}

/*
 * tfSocketWalk function description:
 * Walk down the tree, and for each socket entry call the tree entry
 * processing function. We stop when we have walked down the whole tree,
 * or when the processing function returns with no error, whichever
 * comes first.
 *
 * 1) Initialize errorCode to TM_ENOENT
 * 2) Lock the tree
 * 3) In an outer loop from the current tree root, while errorCode is
 *    not TM_ENOERROR:
 * 4) In an inner loop from the current root, we process the leftmost
 *    socket entries while there is any, and while the processing function
 *    does not return the TM_ENOERROR error code. If the processing
 *    function returns the TM_ENOERROR code, we break out of both loops.
 * 5) After having processed the leftmost socket entry, we process the
 *    sockets in the reuseaddress list if any.
 * 6) Then we get the next subtree, by trying to find the next unprocessed
 *    right subtree (going up the tree while we are a right child, or there
 *    is no right child).
 * 7) Unlock the tree
 */
int tfSocketWalk ( ttIntSocFuncPtr  processFuncPtr,
                   ttVoidPtr        voidPtr )
{
    ttSocketEntryPtr socketPtr;
    ttSocketEntryPtr nextSocketEntryPtr;
    ttSocketEntryPtr reuseAddrSocketPtr;
    ttSocketEntryPtr nextReuseAddrSocketPtr;
    int              errorCode;

    errorCode = TM_ENOENT;

    tm_call_lock_wait(&tm_context(tvSocketRootLock));
/* Start at the root. */
    socketPtr = tm_context(tvSocketTableRootPtr);
    if (socketPtr != (ttSocketEntryPtr)0)
/* Need to check because of possible null empty tree */
    {
        while (errorCode != TM_ENOERROR)
        {
            nextSocketEntryPtr = socketPtr;
            do
/* Process all socketEntry, going down the tree following the left links. */
            {
                socketPtr = nextSocketEntryPtr;
                nextSocketEntryPtr = socketPtr->socRbLeftSocketPtr;
                errorCode = (*processFuncPtr)(socketPtr, voidPtr);
                reuseAddrSocketPtr = socketPtr->socReuseAddrNextPtr;
                while (    (reuseAddrSocketPtr != (ttSocketEntryPtr)0)
                        && (errorCode != TM_ENOERROR) )
/* Process all sockets in reuse address list */
                {
                    nextReuseAddrSocketPtr =
                                      reuseAddrSocketPtr->socReuseAddrNextPtr;
                    errorCode = (*processFuncPtr)( reuseAddrSocketPtr,
                                                   voidPtr );
                    reuseAddrSocketPtr = nextReuseAddrSocketPtr;
                }
            }
            while (    (nextSocketEntryPtr != (ttSocketEntryPtr)0)
                    && (errorCode != TM_ENOERROR) );

            if (errorCode != TM_ENOERROR)
            {
/* At the bottom left */
                nextSocketEntryPtr = socketPtr;
/* Go up the tree while we are a right child, or there is no right child */
                while (    (nextSocketEntryPtr != (ttSocketEntryPtr)0)
                        && (    (    nextSocketEntryPtr->socRbRightSocketPtr
                                  == socketPtr )
                             || ( nextSocketEntryPtr->socRbRightSocketPtr
                                  == (ttSocketEntryPtr)0 ) ) )
                {
                    socketPtr = nextSocketEntryPtr;
                    nextSocketEntryPtr =
                                    nextSocketEntryPtr->socRbParentSocketPtr;
                }
                if (nextSocketEntryPtr != (ttSocketEntryPtr)0)
                {
/*
 * Walk down the subtree starting at the first not yet processed
 * right child. We know that nextSocketEntryPtr->socRbRightSocketPtr is
 * non null because of the check in the while loop above.
 */
                    socketPtr = nextSocketEntryPtr->socRbRightSocketPtr;
                }
                else
                {
                    errorCode = TM_ENOERROR; /* done */
                }
            }
        }
    }
    tm_call_unlock(&tm_context(tvSocketRootLock));
    return errorCode;
}

#else /* !TM_OPTIMIZE_SPEED */

/*
 * For the slow version of these calls, we do not use a tree at all
 * we simply use the left pointer to create a link list
 * For lot's of sockets the lookup is VERY slow.
 * The actual cost (depending on the CPU) is about 0.5% of additional
 * processing per each added socket over the fast version
 * For a small amount of sockets where the sockets have a very short
 * lifespan, this version is better
 * An Example:
 * 32,000 sockets requires about 15% additional processing in the fast version
 * 32,000 sockets requires about 16,640% addition processing in the slow
 * version
 * 256 sockets requires about 4% of additional processing in the fast version
 * 256 sockets requires about 133% of additional processing in the slow
 * version
 */
 
/*
 * Lookup an entry in the link list
 */

ttSocketEntryPtr tfSocketRbLookup ( ttSocketEntryPtr socketRootPtr,
                                    tt32Bit          redBlackKey,
                                    ttIpAddress      remoteIpAddress,
                                    ttIpPort         remotePortNumber,
                                    tt16Bit          flag )
{
    ttSocketEntryPtr retSocketPtr;
    ttSocketEntryPtr socketPtr;
    
    retSocketPtr = TM_SOCKET_ENTRY_NULL_PTR;
    socketPtr = socketRootPtr;
    if (tm_16bit_bits_not_set(flag, TM_SOC_TREE_CO_FLAG))
    {
/* Connectionless search, i.e. non TCP, or TCP listening socket */
        while (socketPtr != TM_SOCKET_ENTRY_NULL_PTR)
        {
            if (    (socketPtr->socRedBlackKey == redBlackKey)
                 && (socketPtr->socCoFlags == flag) )
            {
/* We found it!, so exit */
                retSocketPtr = socketPtr;
/* Exit the while loop */
                break;
            }
            socketPtr = socketPtr->socRbLeftSocketPtr;
        }
/* Exit */
    }
    else
    {
/* TCP Connection oriented search, TM_SOC_TREE_CO_FLAG set. */
        while (socketPtr != TM_SOCKET_ENTRY_NULL_PTR)
        {
            if (    (socketPtr->socRedBlackKey == redBlackKey )
                 && (socketPtr->socPeerLayer4Port == remotePortNumber)
                 &&  tm_ip_match( socketPtr->socPeerIpAddress,
                                  remoteIpAddress ) )
            {
/* We found it!, so exit */
                retSocketPtr = socketPtr;
                break;
            }
            socketPtr = socketPtr->socRbLeftSocketPtr;
        }
    }
    return retSocketPtr;
}

ttSocketEntryPtr tfSocketRbInsert ( ttSocketEntryPtrPtr socketRootPtr,
                                    ttSocketEntryPtr    socketPtr ) 
{
    ttSocketEntryPtr lookupSocketEntryPtr;

/* Look the socket up in the list to make sure we don't add duplicates */
    lookupSocketEntryPtr = tfSocketRbLookup(*socketRootPtr,
                                            socketPtr->socRedBlackKey,
                                            socketPtr->socPeerIpAddress,
                                            socketPtr->socPeerLayer4Port,
                                            socketPtr->socCoFlags );
    if (lookupSocketEntryPtr == TM_SOCKET_ENTRY_NULL_PTR)
    {
/* Does not exist so add it to the beginning*/
        socketPtr->socRbParentSocketPtr = TM_SOCKET_ENTRY_NULL_PTR;
        socketPtr->socRbLeftSocketPtr = *socketRootPtr;
/* If not empty tree */
        if (*socketRootPtr != TM_SOCKET_ENTRY_NULL_PTR)
        {
            (*socketRootPtr)->socRbParentSocketPtr = socketPtr;
        }
        *socketRootPtr = socketPtr;
    }
    return lookupSocketEntryPtr;
}

void tfSocketRbDelete ( ttSocketEntryPtrPtr socketRootPtr,
                        ttSocketEntryPtr    socketPtr )
{
    if (socketPtr == *socketRootPtr)
    {
/* Delete the root */
        *socketRootPtr = socketPtr->socRbLeftSocketPtr;
/* If not empty tree */
        if (*socketRootPtr != TM_SOCKET_ENTRY_NULL_PTR)
        {
            (*socketRootPtr)->socRbParentSocketPtr = TM_SOCKET_ENTRY_NULL_PTR;
        }
    }
    else
    {
/* Delete a link */
/* If it is not the root, it has a parent */
        socketPtr->socRbParentSocketPtr->socRbLeftSocketPtr =
                socketPtr->socRbLeftSocketPtr;
/*
 * But it might be the last entry, so check that it is not before
 * de-referencing it.
 */
        if (socketPtr->socRbLeftSocketPtr != TM_SOCKET_ENTRY_NULL_PTR)
        {
            socketPtr->socRbLeftSocketPtr->socRbParentSocketPtr =
                                         socketPtr->socRbParentSocketPtr;
        }
    }    
    return;
}


/*
 * tfSocketWalk function description:
 * Lock the socket tree.
 * Walk down the socket tree and call the process function for
 * each entry in the socket tree, as long as the process function
 * returns an error (to get the next entry in the tree). If the
 * process function returns TM_ENOERROR, it means that we are done,
 * and we can return, instead of fetching the next entry.
 * Unlock the socket tree.
 * Return the process function error code.
 */
int tfSocketWalk ( ttIntSocFuncPtr  processFuncPtr,
                   ttVoidPtr        voidPtr )
{
    ttSocketEntryPtr socketPtr;
    ttSocketEntryPtr nextSocketEntryPtr;
    ttSocketEntryPtr reuseAddrSocketPtr;
    ttSocketEntryPtr nextReuseAddrSocketPtr;
    int              errorCode;

    tm_call_lock_wait(&tm_context(tvSocketRootLock));
/* Start at the root. */
    socketPtr = tm_context(tvSocketTableRootPtr);
    errorCode = TM_ENOENT;
    while (    (socketPtr != TM_SOCKET_ENTRY_NULL_PTR)
            && (errorCode != TM_ENOERROR) )
    {
        nextSocketEntryPtr = socketPtr->socRbLeftSocketPtr;
        errorCode = (*processFuncPtr)(socketPtr, voidPtr);
        reuseAddrSocketPtr = socketPtr->socReuseAddrNextPtr;
        while (    (reuseAddrSocketPtr != (ttSocketEntryPtr)0)
                && (errorCode != TM_ENOERROR) )
/* Process all sockets in reuse address list */
        {
            nextReuseAddrSocketPtr = reuseAddrSocketPtr->socReuseAddrNextPtr;
            errorCode = (*processFuncPtr)( reuseAddrSocketPtr,
                                           voidPtr );
            reuseAddrSocketPtr = nextReuseAddrSocketPtr;
        }
        socketPtr = nextSocketEntryPtr;
    }
    tm_call_unlock(&tm_context(tvSocketRootLock));
    return errorCode;
}


#endif /* TM_OPTIMIZE_SPEED */

 
void tfSocketFree ( ttSocketEntryPtr socketPtr )
{
    int indx;

/* Unlock the socket */
    tm_call_unlock(&socketPtr->socLockEntry);
/* Free the socket. Put it in the protocol dependent recycle list */
    if (socketPtr->socProtocolNumber == IP_PROTOTCP)
    {
        indx = TM_RECY_TCPVEC;
    }
    else
    {
        indx = TM_RECY_SOCKET;
    }
    tm_recycle_free(socketPtr, indx);
}

/***************** End Of File *****************/
