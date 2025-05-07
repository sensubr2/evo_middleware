/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: BSD Sockets Interface (select)
 *
 * Filename: trselect.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:34  $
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

/* General includes */
#include "ucos.h"

/*API includes*/
#include "apitype.h"
#include "apiofs.h"

/* Intramodule includes */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"


#ifdef TM_PEND_POST_NEEDED
void tfSelectTimeOut(ttVoidPtr pendEntryPtr);
#endif /* TM_PEND_POST_NEEDED */
static int tfSelectCheckList(int             numberOfSockets,
                             ttPendEntryPtr  pendEntryPtr,
                             fd_set        * outListPtr,
                             fd_set TM_FAR * readSocketPtr,
                             fd_set TM_FAR * writeSocketPtr,
                             fd_set TM_FAR * exceptionSocketPtr);

static int tfSelectCheckEvent(int            socketDescriptor,
                              ttPendEntryPtr pendEntryPtr,
                              int            checkMask);



#ifdef TM_PEND_POST_NEEDED
void tfSelectTimeOut(ttVoidPtr pendEntryPtr)
{
   tm_post((ttPendEntryPtr)pendEntryPtr,
           TM_LOCK_ENTRY_NULL_PTR,
           TM_ETIMEDOUT);
}
#endif /* TM_PEND_POST_NEEDED */

/*
 * wait for an event on a socket or a group of sockets
 * select is limited on how deep it goes so we use the
 * stack for items to avoid mallocs
 */
int select(int                     numberOfSockets, 
           fd_set TM_FAR *         readSocketPtr,
           fd_set TM_FAR *         writeSocketPtr,
           fd_set TM_FAR *         exceptionSocketPtr,
           const struct timeval TM_FAR * timeOutPtr)
{
/* each fd_set is 32 Bytes which means 96 bytes on the stack */ 
    fd_set          outList[3];
    ttPendEntryPtr  pendEntryPtr;
    int             numberHits;
    int             errorCode;
#ifdef TM_PEND_POST_NEEDED
/* 
 * The pend entry on the stack avoids a malloc and recycle 
 * since the life of the pend entry is the life of select
 */
    ttTimerPtr      timerEntryPtr;
    tt32Bit         timeOut;
    tt8Bit          hasPended; /* instead of decreasing pendPostCount */
    tt8Bit          allocatePendEntry;
    
    hasPended = TM_8BIT_ZERO;
    timeOut = TM_L(0); /* for compiler warning */
    if (tvPendPostEnabled != TM_8BIT_ZERO)
    {
        errorCode = TM_ENOERROR;
        allocatePendEntry = TM_8BIT_YES;
        if (timeOutPtr != (struct timeval TM_FAR *)0)
        {
            timeOut = ((tt32Bit)(timeOutPtr->tv_usec)/TM_L(1000))+
                      ((tt32Bit)(timeOutPtr->tv_sec)*TM_MSECS_PER_SECOND);
            if (timeOut == TM_L(0))
            {
/*
 * We do not need to allocate a pend entry, if the user wants to return
 * right away.
 */
                allocatePendEntry = TM_8BIT_ZERO;
            }
        }
        if (allocatePendEntry != TM_8BIT_ZERO)
        {
            pendEntryPtr = (ttPendEntryPtr)tm_recycle_alloc(
                                             (unsigned)sizeof(ttPendEntry),
                                             TM_RECY_SELPEND );
            if (pendEntryPtr == TM_PEND_ENTRY_NULL_PTR)
            {
/* return TM_ENOBUFS error, if non blocking select return no hit */
                errorCode = TM_ENOBUFS;
            }
            else
            {
/* Pend entry is zeroed in tm_select_pend_alloc() */
/* Create a Pend semaphore */
                (void)tfCreatePendEntry(pendEntryPtr);
            }
        }
        else
        {
            pendEntryPtr = TM_PEND_ENTRY_NULL_PTR;
        }
    }
    else
#endif /* TM_PEND_POST_NEEDED */
    {
        pendEntryPtr = TM_PEND_ENTRY_NULL_PTR;
        errorCode = TM_ENOERROR;
        timeOutPtr = timeOutPtr;
    }
    tm_bzero(outList, sizeof(outList));
    numberHits = tfSelectCheckList( numberOfSockets, pendEntryPtr, outList,
                                    readSocketPtr, writeSocketPtr,
                                    exceptionSocketPtr );

    if (numberHits == TM_SOCKET_ERROR)
    {
/* Remember we failed, but execute common pendEntry clean up code. */
#ifdef TM_PEND_POST_NEEDED
        if (errorCode == TM_ENOERROR)
#endif /* TM_PEND_POST_NEEDED */
/*
 * Only set the error, if not already set (if we failed to allocate the
 * pend entry).
 */
        {
            errorCode = TM_EBADF;
        }
    }
#ifdef TM_PEND_POST_NEEDED
    if (tvPendPostEnabled != TM_8BIT_ZERO)
    {
        if (pendEntryPtr != TM_PEND_ENTRY_NULL_PTR)
        {
            if (numberHits == 0)
            {
/* Check to see if we need to pend */
                if (timeOutPtr != (struct timeval TM_FAR *)0)
                {
/* Select has a non zero timeout (since pendEntryPtr is non null) */
                    timerEntryPtr = tfTimerAdd(tfSelectTimeOut,
                                               pendEntryPtr,
                                               timeOut,
                                               TM_TIM_AUTO);
                    hasPended = TM_8BIT_YES;
                    (void)tfKernelPendCountSem((ttUserGenericUnionPtr)&(
                        pendEntryPtr->pendSemaphorePtr->couCountSem));
/* Remove our timer */
                    tfTimerLockedRemove(timerEntryPtr);
                }
                else
                {
/* Block forever */
                    hasPended = TM_8BIT_YES;
                    (void)tfKernelPendCountSem((ttUserGenericUnionPtr)&(
                            pendEntryPtr->pendSemaphorePtr->couCountSem));
                }
            }
/*
 * This code is to allow us to clean up a semaphore that was posted
 * to but never pended on, if we free it back to the system
 * without cleaning it up, the counting semaphore could aleady
 * have a post to it when we recycle it. Also recycle the counting
 * semaphore.
 */
/* Clean up our pend entries */
            numberHits = tfSelectCheckList(numberOfSockets,
                            TM_PEND_ENTRY_NULL_PTR, outList, readSocketPtr,
                            writeSocketPtr, exceptionSocketPtr);
            tm_kernel_set_critical;
/* Check to see if we posted and have never actually pended */
            if (    (pendEntryPtr->pendPostCount > 0)
                 && (hasPended == TM_8BIT_ZERO) )
            {
                tm_kernel_release_critical;
/* 
 * If so, then go ahead and pend since it will return right away
 * and let the system reset the counting semaphore value.
 */
                 (void)tfKernelPendCountSem((ttUserGenericUnionPtr)&(
                        pendEntryPtr->pendSemaphorePtr->couCountSem));
                tm_kernel_set_critical;
            }
/* Recycle the counting semaphore */
            tfRecycleSemaphore(pendEntryPtr->pendSemaphorePtr);
            tm_kernel_release_critical;
/*
 * Recycle the pendEntry
 */
            tm_recycle_free(pendEntryPtr, TM_RECY_SELPEND);
        }
        else
        {
            if (errorCode == TM_ENOBUFS)
/* No pend entry because we did not have enough memory */
            {
                if (numberHits > 0)
/* We got some hits without pending */
                {
                    errorCode = TM_ENOERROR;
                }
            }
        }
    }
#endif /* TM_PEND_POST_NEEDED */
    if (errorCode != TM_ENOERROR)
    {
        numberHits = TM_SOCKET_ERROR; /* ignore result of clean-up call */
/* NOTE: RECORD THE ERROR for socket index TM_SOCKET_ERROR */
        tfSocketErrorRecord(TM_SOCKET_ERROR, errorCode);
    }
    else
    {
        if (readSocketPtr != (fd_set TM_FAR *)0)
        {
            tm_bcopy(&outList[0], readSocketPtr, sizeof(fd_set));
        }
        if (writeSocketPtr != (fd_set TM_FAR *)0)
        {
            tm_bcopy(&outList[1], writeSocketPtr, sizeof(fd_set));
        }
        if (exceptionSocketPtr != (fd_set TM_FAR *)0)
        {
            tm_bcopy(&outList[2], exceptionSocketPtr, sizeof(fd_set));
        }
    }
    return (numberHits);
}

static int tfSelectCheckList(int             numberOfSockets,
                             ttPendEntryPtr  pendEntryPtr,
                             fd_set        * outListPtr,
                             fd_set TM_FAR * readSocketPtr,
                             fd_set TM_FAR * writeSocketPtr,
                             fd_set TM_FAR * exceptionSocketPtr)
{
    int     selectIndex;
    int     bitIndex;
    int     fdsBitsIndex;
    fd_mask bitSet;
    fd_mask readMask;
    fd_mask writeMask;
    fd_mask exceptionMask;
    int     socketDescriptor;
    int     numberHits;
    int     checkMask;
    int     retMask;
    int     upperBitIndex;
    
    numberHits = 0;
/* LOCK the array to get the socket entries */
    tm_lock_wait(&tm_context(tvSocketArrayLock));
    for ( selectIndex = 0;
          selectIndex < numberOfSockets;
          selectIndex += (int)NFDBITS )
    {
        bitSet = (fd_mask)1;
        fdsBitsIndex = selectIndex/(int)NFDBITS;
/* Upper bit index in a given set */
        upperBitIndex = numberOfSockets - selectIndex;
/* 
 * Take the minimum of NFDBITS (biggest index number in a given set) and 
 * upperBitIndex. No need to check further if we have reached the 
 * index in a given set, corresponding to the number of sockets. 
 */
        if (upperBitIndex > (int)NFDBITS)

        {
            upperBitIndex = (int)NFDBITS;
        }
/* Move as much code as possible out of the loop */
        if (readSocketPtr != (fd_set TM_FAR *)0)
        {
            readMask = readSocketPtr->fds_bits[fdsBitsIndex];
        }
        else
        {
            readMask = (fd_mask)0;
        }
        if (writeSocketPtr != (fd_set TM_FAR *)0)
        {
            writeMask = writeSocketPtr->fds_bits[fdsBitsIndex];
        }
        else
        {
            writeMask = (fd_mask)0;
        }
        if (exceptionSocketPtr != (fd_set TM_FAR *)0)
        {
            exceptionMask = exceptionSocketPtr->fds_bits[fdsBitsIndex];
        }
        else
        {
            exceptionMask = (fd_mask)0;
        }
        if (    (readMask != (fd_mask)0) 
             || (writeMask != (fd_mask)0) 
             || (exceptionMask != (fd_mask)0) )
/* At least one non zero mask */
        {
            for (bitIndex = 0; (bitIndex < upperBitIndex); bitIndex++)
            {
                checkMask = 0;
                if (bitSet & readMask)
                {
                    checkMask |= TM_SELECT_READ;
                }
                if (bitSet & writeMask)
                {
                    checkMask |= TM_SELECT_WRITE;
                }
                if (bitSet & exceptionMask)
                {
                    checkMask |= TM_SELECT_EXCEPTION;
                }
                if (checkMask != 0)
                {
                    socketDescriptor= selectIndex + bitIndex;
                    retMask = tfSelectCheckEvent( socketDescriptor,
                                                  pendEntryPtr,
                                                  checkMask);
                    if (retMask != 0)
                    {
                        if (retMask & TM_SELECT_READ)
                        {
                            outListPtr[0].fds_bits[fdsBitsIndex] |= bitSet;
                            numberHits++;
                        }
                        if (retMask & TM_SELECT_WRITE)
                        {
                            outListPtr[1].fds_bits[fdsBitsIndex] |= bitSet;
                            numberHits++;
                        }
                        if (retMask & TM_SELECT_EXCEPTION)
                        {
                            outListPtr[2].fds_bits[fdsBitsIndex] |= bitSet;
                            numberHits++;
                        }
                    }
                }    
                bitSet = (fd_mask)((ttUser32Bit)bitSet << 1);
            }
        }
    }
/* UNLOCK the array */
    tm_unlock(&tm_context(tvSocketArrayLock));
    return (numberHits);
}

static int tfSelectCheckEvent(int            socketDescriptor,
                              ttPendEntryPtr pendEntryPtr,
                              int            checkMask)
{
    int              retCode;
    tt8Bit           protocol;
    ttSocketEntryPtr socketEntryPtr;
    ttTcpVectPtr     conReqTcpVectPtr;
#define tcpVectPtr       ((ttTcpVectPtr)socketEntryPtr)
#define conReqSocketPtr  ((ttSocketEntryPtr)conReqTcpVectPtr)

    socketEntryPtr = tm_context(tvSocketArray)[socketDescriptor];

/* Check the socket descriptor to see if it is valid */
    if (socketEntryPtr == TM_SOCKET_ENTRY_NULL_PTR)
    {
/* BUG ID 139 */
/* Register an invalid/closed socket descriptor as a READ, WRITE hit */
        retCode = TM_SELECT_READ | TM_SELECT_WRITE;
        goto selectCheckEventFinish;
    }

/* LOCK the socket entry */
    tm_lock_wait(&(socketEntryPtr->socLockEntry));
    retCode = 0;
    protocol = socketEntryPtr->socProtocolNumber;
    if (checkMask & TM_SELECT_READ)
    {
        if (socketEntryPtr->socRecvQueueBytes != 0)
        {
/* we have data */
            retCode |= TM_SELECT_READ;
        }
        else
        {
            if (protocol == IP_PROTOTCP)
/* TCP protocol */
            {
/* Check for an accept event */
                if ( tm_16bit_all_bits_set(
                           socketEntryPtr->socFlags,
                           TM_SOCF_LISTENING|TM_SOCF_IN_TREE|TM_SOCF_OPEN ) )
/* Socket is in the tree and is a listening socket */
                {
                    conReqTcpVectPtr = tcpVectPtr->tcpsConReqNextPtr;
                    while (conReqTcpVectPtr != tcpVectPtr)
                    {
/* Find an established connection on a not yet accepted socket */
                        if (     (tm_16bit_one_bit_set(
                                                   conReqSocketPtr->socFlags,
                                                   TM_SOCF_CONNECTED))
/* established */
                              && (tm_16bit_bits_not_set(
                                                   conReqSocketPtr->socFlags,
                                                   TM_SOCF_OPEN )) )
/* not yet accepted */
                        {
                            retCode |= TM_SELECT_READ;
/* tell the user about it */
                            break; /* out of the while loop */
                        }
                        conReqTcpVectPtr =
                                          conReqTcpVectPtr->tcpsConReqNextPtr;
                    }
                }
/* Check for TCP receive error */
                if (    ((retCode & TM_SELECT_READ) == 0)
                     && (socketEntryPtr->socRecvError == 0) )
                {
                    socketEntryPtr->socRecvError =
                             (tt16Bit)tfTcpRecv((ttTcpVectPtr)socketEntryPtr);
                }
            }
            if (socketEntryPtr->socRecvError != 0)
            {
/* recv error registers as read bit for select */
                retCode |= TM_SELECT_READ;
            }
        }
    }
    if (checkMask & TM_SELECT_WRITE)
    {
        if ( socketEntryPtr->socMaxSendQueueBytes -
             socketEntryPtr->socSendQueueBytes >=
                                        socketEntryPtr->socLowSendQueueBytes )
        {
            if (protocol == IP_PROTOTCP)
            {
/*
 * Allow send only after socket is connected. If user has issued a
 * shutdown let the user know about it too.
 */
                if ( tm_16bit_one_bit_set(socketEntryPtr->socFlags,
                                TM_SOCF_CONNECTED|TM_SOCF_NO_MORE_SEND_DATA) )
                {                
                    retCode |= TM_SELECT_WRITE;
                }
            }
            else
            {     
/* Connectionless and we have space */
                retCode |= TM_SELECT_WRITE;
            }
        }
        if (socketEntryPtr->socSendError != 0)
        {
/* send error registers as write bit for select */
            retCode |= TM_SELECT_WRITE;
        }
    }
    if (checkMask & TM_SELECT_EXCEPTION)
    {
/* If in urgent mode, or at Out of band mark */
        if (    (socketEntryPtr->socOobMark != TM_UL(0))
             || (tm_16bit_one_bit_set(socketEntryPtr->socFlags,
                                   TM_SOCF_RCVATMARK)) )
        {
            retCode |= TM_SELECT_EXCEPTION;
        }
    }
#ifdef TM_PEND_POST_NEEDED
    socketEntryPtr->socSelectPendEntryPtr=pendEntryPtr;
    if (pendEntryPtr == TM_PEND_ENTRY_NULL_PTR)
    {
        socketEntryPtr->socSelectFlags = 0;
    }
    else
    {
        socketEntryPtr->socSelectFlags = (tt16Bit)checkMask;
    }    
#else  /* !TM_PEND_POST_NEEDED */
    pendEntryPtr = pendEntryPtr;
#endif /* TM_PEND_POST_NEEDED */
    tm_unlock(&(socketEntryPtr->socLockEntry));

selectCheckEventFinish:
    return(retCode);

#undef tcpVectPtr
#undef conReqSocketPtr
}
