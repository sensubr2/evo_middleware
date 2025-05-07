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
 * Description: Critical Section Locking
 * Filename: trlock.c
 * Author: Paul
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:52  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 

/* ANSI includes */
#include <string.h>

/* Intramodule includes */
#include "trsocket.h" 
#include "trmacro.h"

#if ( (defined(TM_LOCK_NEEDED) || defined(TM_PEND_POST_NEEDED)) )
/*
 * Include
 */
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"

#else  /* ( (defined(TM_LOCK_NEEDED) || defined(TM_PEND_POST_NEEDED))  */

/* Suppress PC-LINT compile error for unused header files */
#ifdef TM_LINT
LINT_UNUSED_HEADER
#endif/* TM_LINT */

#endif  /* ( (defined(TM_LOCK_NEEDED) || defined(TM_PEND_POST_NEEDED))  */

/*
 * tfLock
 * Gains a lock on a resource
 * Each resource must have an unique ttLockEntry
 */

#ifdef TM_LOCK_NEEDED
int tfLock( ttLockEntryPtr entryToLockPtr,
            tt8Bit         flag)
{
/* Return Code */
    int                status;
/* Local to avoid multiple dereference */
    tt8Bit             lockCount;
/* New semaphore from Kernel to add to queue */
    ttCountSemPtr      lockSemaphorePtr;
    int                kernelErrorCode;


/*
 * Loop if we have to create a semaphore to avoid system call in critical
 * section
 */
    do
    {
        status = TM_LOC_OKAY;
/* set the critical section */
        tm_kernel_set_critical;

/* increment and check the resource lock count */
        lockCount = ++(entryToLockPtr->locCount);
/* If the entry's lock count is 1 then */
        if (lockCount == 1)
        {
/* release the critical section */
            tm_kernel_release_critical;
        }
        else
        {
#ifdef TM_ERROR_CHECKING
/* Should always be NonZero */
            if (lockCount != 0)
            {
#endif /* TM_ERROR_CHECKING */
/* if the entry's lock count is greater than one and we cannot wait */
                if (flag == TM_LOC_NOWAIT)
                {
/* Set the Lock Count back to where we found it */
                    --(entryToLockPtr->locCount);

/* release the critical section*/
                    tm_kernel_release_critical;

/* return would block */
                    status = TM_LOC_WOULDBLOCK;
                }
/* if the entry's lock count is greater than one */
                else
                {
/* check to see if we have created a semaphore */
                    if (entryToLockPtr->locCountSemValid)
                    {
/* release the critical section*/
                        tm_kernel_release_critical;
/* pend on the semaphore */
                        kernelErrorCode =
                            tfKernelPendCountSem((ttUserGenericUnionPtr)
                              &(entryToLockPtr->locCountSemPtr->couCountSem));
                        if (kernelErrorCode == TM_KERN_ERROR)
                        {
#ifdef TM_ERROR_CHECKING
                            tfKernelError("tfLock",
                                    "tfKernelPendCountSem On Old Sem Failed");
#endif /* TM_ERROR_CHECKING */
/* Severe Error */
                            tm_thread_stop;
                        }

                    }
/* If we have not created a semaphore */
                    else
                    {
/* obtain a semaphore from the unused counting semaphore list */
                        if (tvCountSemListPtr != TM_LOC_NULL_PTR)
                        {
/* if there was one available, save it in this lock entry */
                            entryToLockPtr->locCountSemPtr =
                                                            tvCountSemListPtr;
                            entryToLockPtr->locCountSemValid = 1;

/* update the counting semaphore list */
                            tvCountSemListPtr = tvCountSemListPtr->couNext;

/* release the critical section*/
                            tm_kernel_release_critical;

/* pend on the semaphore */
                            kernelErrorCode =
                                tfKernelPendCountSem((ttUserGenericUnionPtr)
                              &(entryToLockPtr->locCountSemPtr->couCountSem));
                            if (kernelErrorCode == TM_KERN_ERROR)
                            {
#ifdef TM_ERROR_CHECKING
                                tfKernelError("tfLock",
                                    "tfKernelPendCountSem On New Sem Failed");
#endif /* TM_ERROR_CHECKING */
/* Severe Error */
                                tm_thread_stop;
                            }

                        }
                        else
                        {
/* Decrement the resource lock count */
                            --(entryToLockPtr->locCount);

/* release the critical section*/
                            tm_kernel_release_critical;

/* Go to operating system and get a counting semaphore */
                            lockSemaphorePtr = (ttCountSemPtr)
                               tm_kernel_malloc((unsigned)sizeof(ttCountSem));
                            if (lockSemaphorePtr == TM_LOC_NULL_PTR)
                            {
#ifdef TM_ERROR_CHECKING
                                tfKernelError("tfLock",
                                              "tfKernelMallac Failed");
#endif /* TM_ERROR_CHECKING */
/* Severe Error */
                                tm_thread_stop;
                            }    
                            kernelErrorCode = 
                            tfKernelCreateCountSem((ttUserGenericUnionPtr)&
                                             (lockSemaphorePtr->couCountSem));
                            if (kernelErrorCode == TM_KERN_ERROR)
                            {
#ifdef TM_ERROR_CHECKING
                                tfKernelError("tfLock",
                                             "tfKernelCreateCountSem Failed");
#endif /* TM_ERROR_CHECKING */
/* Severe Error */
                                tm_thread_stop;
                            }

/* Save it in the queue */
                            tm_kernel_set_critical;
                            tfRecycleSemaphore(lockSemaphorePtr);
                            tm_kernel_release_critical;
                            status = TM_LOC_INCOMPLETE;
                        }
                    }
                }

#ifdef TM_ERROR_CHECKING
            }
/* Should Never Happen */
            else
            {
/* release the critical section */
                tm_kernel_release_critical;
                tfKernelError("tfLock","Lock Count Overflow");
/* Severe Error */
                tm_thread_stop;
            }
#endif /* TM_ERROR_CHECKING */
        }
    }
/* End of Loop */
    while(status == TM_LOC_INCOMPLETE);

/* Go ahead and return the status */
    return status;
}

/*
 * tfUnLock
 * Release a lock previously obtained
 */

void tfUnLock( ttLockEntryPtr entryToUnLockPtr)
{
/* Local to avoid multiple dereference */
    tt8Bit             lockSemValid;
/* Local to allow us to exit critical section */
    ttCountSemPtr      lockSemaphorePtr;
    int                kernelErrorCode;

/* Set the critical section and decrement the lock count for the entry */
    tm_kernel_set_critical;

/* save the valid flag to avoid multiple dereference */
    lockSemValid = entryToUnLockPtr->locCountSemValid;

/* If nobody else is waiting on this lock */
    if ( --(entryToUnLockPtr->locCount) == 0)
    {
/* If there is a semaphore to be freed */
        if (lockSemValid == 1)
        {
/* Free the semaphore back to the semaphore queue */
            tfRecycleSemaphore(entryToUnLockPtr->locCountSemPtr);
/* Clear the lock entry of the semaphore since we put it on the free list */
            entryToUnLockPtr->locCountSemValid = 0;
        }
/* Ok to exit critical section here */
        tm_kernel_release_critical;
/* Return Sucess */
    }
    else
    {
/* Other people are waiting */
        lockSemaphorePtr = entryToUnLockPtr->locCountSemPtr;

/* Since we saved the semaphore we can release the critical section */
        tm_kernel_release_critical;

#ifdef TM_ERROR_CHECKING
/* We should have a valid semaphore saved away here */
        if (lockSemValid == 1)
        {
#endif /* TM_ERROR_CHECKING  */

/* If other people are waiting then we should signal them */
            kernelErrorCode = tfKernelPostCountSem((ttUserGenericUnionPtr)
                                            &(lockSemaphorePtr->couCountSem));

            if (kernelErrorCode == TM_KERN_ERROR)
            {
#ifdef TM_ERROR_CHECKING
                tfKernelError("tfUnLock","tfKernelPostCountSem");
#endif /* TM_ERROR_CHECKING */
                tm_thread_stop;
            }
#ifdef TM_ERROR_CHECKING
        }
        else
        {
/* 
 * Other people were waiting for this semaphore, but there is no
 * Semaphore.  Something is corrupt and should never happen
 */
            tfKernelError("tfUnLock","Lock is Corrupt");
            tm_thread_stop;
        }
#endif /* TM_ERROR_CHECKING  */
    }
}

#ifdef TM_ERROR_CHECKING

/* Array of maximum locks to check */
struct tsLockCheck    tvLockCheckArray[TM_MAX_LOCK_CHECK];

/* Parallel Check of numberLocs locks */
static void tfLockCheckVarCount (int numberLocks);

/* Timeout to unlock a lock */
void tfLockCheckTimeout(ttVoidPtr);

/*
 * Function Description:
 * Check that the locking mechanism is operating correctly
 * Calls tfLockCheckVarCount() to check if lock works with different
 * number of locks
 */
void tfLockCheck (void)
{
    int i;

    tm_bzero((ttVoidPtr)&tvLockCheckArray[0], sizeof(tvLockCheckArray));
    i = 0;
/* Sequential check */
    while (i < TM_MAX_LOCK_CHECK)
    {
        i++;
        tfLockCheckVarCount(1);
    }
/* Parallel check of TM_MAX_LOCK_CHECK */
    tfLockCheckVarCount(TM_MAX_LOCK_CHECK);
}


/*
 * Timeout function to unlock a locked entry that the check function
 * should be waiting on.
 */
void tfLockCheckTimeout (ttVoidPtr timerArgPtr)
{
    ttLockCheckPtr lockCheckPtr;

    lockCheckPtr = (ttLockCheckPtr)timerArgPtr;
    lockCheckPtr->lckFlag = 0;
    tm_call_unlock(&lockCheckPtr->lckLockEntry);
}

/*
 * Parallel check of numberLocks locks
 */
static void tfLockCheckVarCount (int numberLocks)
{
    int i;

    i = 0;
/* Lock all the entries up to numberLocks */
    while (i < numberLocks)
    {
/* Lock the entry */
        tm_call_lock_wait(&tvLockCheckArray[i].lckLockEntry);
        tvLockCheckArray[i].lckFlag = 1;
/* Call the timer to unlock */
        (void)tfTimerAdd( tfLockCheckTimeout,
                    (ttVoidPtr)&tvLockCheckArray[i],
                    (tt32Bit)( TM_LOCK_CHECK_DELAY + (i * 100) ),
                    0 );
        i++;
    }
    i = 0;
/* Wait on each entry up to numberLocks to wait for the timer to fire */
    while (i < numberLocks)
    {
        tm_call_lock_wait(&tvLockCheckArray[i].lckLockEntry);
/* Timer should have unlocked, otherwise we have a bug */
        if (    (tvLockCheckArray[i].lckFlag != 0)
             || (tvLockCheckArray[i].lckLockEntry.locCount != 1) )
        {
/*
 * Timer has not been fired, so entry has not been unlocked. We should not
 * be here.
 */
            if (tvLockEnabled == 0)
            {
                tfKernelWarning( "tfLockCheck",
                                 "Treck Locking is not enabled.\n" );
            }
            else
            {
                tfKernelError("tfLockCheck", "Treck Locking FAILED.\n");
            }
        }
        else
        {
            tfKernelWarning("tfLockCheck", "Treck Locking is WORKING.\n");
        }
        tm_call_unlock(&tvLockCheckArray[i].lckLockEntry);
        i++;
    }
    return;
}

#endif /* TM_ERROR_CHECKING */

#else /* TM_LOCK_NEEDED */
int tvLockDummy = 0;
#endif /* TM_LOCK_NEEDED */

#ifdef TM_PEND_POST_NEEDED
/* 
 * Wait forever on an event 
 * The lock entry is passed in so that we can create and save the pend entry
 * before we unlock and call the Kernel Semaphore Pend
 * Upon return we lock it again
 * NOTE: Only works on LOCKS with TM_LOC_WAIT flag set
 * Return error status
 */
int tfPend(ttPendEntryPtr pendEntryPtr, ttLockEntryPtr lockEntryPtr)
{
    ttCountSemPtr      pendSemaphorePtr;   
    int                errorCode;
    int                kernelErrorCode;

    if (tvPendPostEnabled != TM_8BIT_ZERO)
    {
        pendSemaphorePtr = tfCreatePendEntry(pendEntryPtr);
        tm_call_unlock(lockEntryPtr);
/* pend on the semaphore */
        kernelErrorCode = tfKernelPendCountSem((ttUserGenericUnionPtr)
                                         &(pendSemaphorePtr->couCountSem));
        if (kernelErrorCode == TM_KERN_ERROR)
        {
#ifdef TM_ERROR_CHECKING
            tfKernelError("tfPend",
                          "tfKernelPendCountSem On New Sem Failed");
#endif /* TM_ERROR_CHECKING */
/* Severe Error */
            tm_thread_stop;
        }
        tm_kernel_set_critical;
        if (    ( pendEntryPtr->pendCount == 0 )
             && ( pendEntryPtr->pendSemaphorePtr != TM_LOC_NULL_PTR ) )
        {
            
            pendEntryPtr->pendSemaphorePtr = TM_LOC_NULL_PTR;
/* Free the semaphore back to the semaphore queue */
            tfRecycleSemaphore(pendSemaphorePtr);
        }
        errorCode = (int)pendEntryPtr->pendStatus;
        tm_kernel_release_critical;
        tm_call_lock_wait(lockEntryPtr);
#ifndef TM_LOCK_NEEDED
/* To get rid of unused parameter warning for no lock systems */
        lockEntryPtr = lockEntryPtr;
#endif /* TM_LOCK_NEEDED */
    }
    else
    {
        errorCode = TM_EWOULDBLOCK;
    }
    return errorCode;
}


/*
 * Post an Event to some task that is waiting
 */
void tfPost( ttPendEntryPtr pendEntryPtr, ttLockEntryPtr lockEntryPtr,
             int errorCode)
{
/* Local to allow us to exit critical section */
    ttCountSemPtr      pendSemaphorePtr;   
    int                kernelErrorCode;

/* Set the critical section and decrement the lock count for the entry */
    tm_kernel_set_critical;

    pendSemaphorePtr = pendEntryPtr->pendSemaphorePtr;
/* Make sure that we have a pending semaphore */
    if (pendSemaphorePtr != TM_LOC_NULL_PTR)
    {
        pendEntryPtr->pendStatus = (tt16Bit)errorCode;
        while (pendEntryPtr->pendCount > 0)
        {
/* Count how many times we called the OS to POST */
            pendEntryPtr->pendPostCount++;
/* Other people are waiting */
            pendEntryPtr->pendCount--;

/* Since we saved the semaphore we can release the critical section */
            tm_kernel_release_critical;

#ifdef TM_LOCK_NEEDED
            if (lockEntryPtr != TM_LOCK_ENTRY_NULL_PTR)
            {
                tm_unlock(lockEntryPtr);
            }
#else
/* To get rid of unused parameter warning for no lock systems */
            lockEntryPtr = lockEntryPtr;
#endif /* TM_LOCK_NEEDED */

/* We unlock to allow other tasks to run after the post */

/* If other people are waiting then we should signal them */
            kernelErrorCode = tfKernelPostCountSem((ttUserGenericUnionPtr)
                                          &(pendSemaphorePtr->couCountSem));

             if (kernelErrorCode == TM_KERN_ERROR)
             {
#ifdef TM_ERROR_CHECKING
                 tfKernelError("tfUnLock", "tfKernelPostCountSem");
#endif /* TM_ERROR_CHECKING */
                 tm_thread_stop;
             }


#ifdef TM_LOCK_NEEDED
            if (lockEntryPtr != TM_LOCK_ENTRY_NULL_PTR)
            {
                tm_lock_wait(lockEntryPtr);
            }
#endif /* TM_LOCK_NEEDED */
            tm_kernel_set_critical;
            if (pendEntryPtr->pendPostCount == 0)
            {
                break;
            }
        }
    }
    tm_kernel_release_critical;
}

/*
 * Create a pend entry (but don't pend on it yet)
 * used by select(), and tfPend. Always called in a critical section.
 */
ttCountSemPtr tfCreatePendEntry (ttPendEntryPtr pendEntryPtr)
{
/* Local to allow us to exit critical section */
    ttCountSemPtr      pendSemaphorePtr;   
    int                kernelErrorCode;

/* set critical section */
    tm_kernel_set_critical;
    if (pendEntryPtr->pendSemaphorePtr == TM_LOC_NULL_PTR)
    {
/* obtain a semaphore from the unused counting semaphore list */
        if (tvCountSemListPtr != TM_LOC_NULL_PTR)
        {
/* If there was one available, save it */
            pendSemaphorePtr = tvCountSemListPtr;
/* update the counting semaphore list */
            tvCountSemListPtr = tvCountSemListPtr->couNext;
        }
        else
        {
/* release the critical section*/
            tm_kernel_release_critical;
/* Go to operating system and get a counting semaphore */
            pendSemaphorePtr = (ttCountSemPtr)tm_kernel_malloc(
                                                (unsigned)sizeof(ttCountSem));
            if (pendSemaphorePtr == TM_LOC_NULL_PTR)
            {
#ifdef TM_ERROR_CHECKING
                tfKernelError("tfPend","tm_kernel_malloc Failed");
#endif /* TM_ERROR_CHECKING */
/* Severe Error */
                tm_thread_stop;
            }
            kernelErrorCode = tfKernelCreateCountSem((ttUserGenericUnionPtr)
                                           &(pendSemaphorePtr->couCountSem));
            if (kernelErrorCode == TM_KERN_ERROR)
            {
#ifdef TM_ERROR_CHECKING
                tfKernelError("tfPend","tfKernelCreateCountSem Failed");
#endif /* TM_ERROR_CHECKING */
/* Severe Error */
                tm_thread_stop;
            }
/* set the critical section */
            tm_kernel_set_critical;
        }
/* initialize pendEntry with new semaphore */
        pendEntryPtr->pendSemaphorePtr = pendSemaphorePtr;
        pendEntryPtr->pendPostCount = 0;
        pendEntryPtr->pendCount = 1;
        pendEntryPtr->pendStatus = (tt16Bit)0;
    }
    else
    {
        pendSemaphorePtr = pendEntryPtr->pendSemaphorePtr;
        pendEntryPtr->pendCount++;
    }
/* release the critical section*/
    tm_kernel_release_critical;
    return pendSemaphorePtr;
}
#else /* TM_PEND_POST_NEEDED */
int tvPendPostDummy = 0;
#endif /* TM_PEND_POST_NEEDED */

#if ( (defined(TM_LOCK_NEEDED) || defined(TM_PEND_POST_NEEDED)) )
/*
 * Insert counting semaphore in list of free counting semaphores.
 * Always called in critical section.
 */
void tfRecycleSemaphore (ttCountSemPtr semaphorePtr)
{
    semaphorePtr->couNext = tvCountSemListPtr;
    tvCountSemListPtr = semaphorePtr;
    return;
}
#endif  /* ( (defined(TM_LOCK_NEEDED) || defined(TM_PEND_POST_NEEDED))  */
