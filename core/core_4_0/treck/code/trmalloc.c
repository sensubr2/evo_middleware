/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: Treck User Malloc/Free functions
 *
 * Filename: trmalloc.c
 * Author: Odile
 * Date Created: 02/18/99
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:52  $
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
 
#include "trsocket.h" /* For TM_USE_SHEAP */
#include "trmacro.h"  /* For LINT_UNUSED_HEADER */
#ifdef TM_USE_SHEAP
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"


/*
 * User malloc, and free functions to be used with the Treck simple
 * heap.
 */

/*
 * Local macros
 */

/*
 * Malloc buffer sizes in first Malloc buffer queue (non indexed buffer
 * queue).
 */
#define TM_MBUF_Q0_SIZE                64 /* 0 - 64 */
/*
 * Malloc buffers sizes in malloc buffer queues (indexed buffer queues).
 */
#define TM_MBUF_Q1_SIZE               128 /* 65 - 128 */
#define TM_MBUF_Q2_SIZE               256 /* 129 - 256 */
#define TM_MBUF_Q3_SIZE               512 /* 257 - 512 */
#define TM_MBUF_Q4_SIZE              1024 /* 513 - 1024 */
#define TM_MBUF_Q5_SIZE              2048 /* 1025 - 2048 */
#define TM_MBUF_Q6_SIZE              4096 /* 2049 - 4096 */

/*
 * Shift to map size to a look up index in the table of malloc buffer
 * queues
 */
#define TM_MALLOC_SHIFT      7
/* (4096) >> TM_MALLOC_SHITF (we recycle buffers up to 4096 bytes) */
#define TM_MALLOC_LOOKUP_MAX 32

#define TM_RAW_MEMORY_NULL_PTR      (ttRawMemoryPtr)0
#define TM_RAW_MEMORY_NULL_PTRPTR   (ttRawMemoryPtrPtr)0

/*
 * local types
 */
typedef ttRawMemoryPtr  TM_FAR * ttRawMemoryPtrPtr;

typedef struct tsMallocLookup
{
    ttRawMemoryPtrPtr malQueuePtrPtr;
    unsigned          malRoundedSize;
} ttMallocLookup;

/*
 * Local variables
 */

/* Lookup table (from size to a queue) */
const ttMallocLookup tlMallocLookup[] =
{
/* 0 */ {&tvUserBufQ1ListPtr, TM_MBUF_Q1_SIZE},
/* 1 */ {&tvUserBufQ2ListPtr, TM_MBUF_Q2_SIZE},
/* 2 */ {&tvUserBufQ3ListPtr, TM_MBUF_Q3_SIZE},
/* 3 */ {&tvUserBufQ3ListPtr, TM_MBUF_Q3_SIZE},
/* 4 */ {&tvUserBufQ4ListPtr, TM_MBUF_Q4_SIZE},
/* 5 */ {&tvUserBufQ4ListPtr, TM_MBUF_Q4_SIZE},
/* 6 */ {&tvUserBufQ4ListPtr, TM_MBUF_Q4_SIZE},
/* 7 */ {&tvUserBufQ4ListPtr, TM_MBUF_Q4_SIZE},
/* 8 */ {&tvUserBufQ5ListPtr, TM_MBUF_Q5_SIZE},
/* 9 */ {&tvUserBufQ5ListPtr, TM_MBUF_Q5_SIZE},
/* 10 */{&tvUserBufQ5ListPtr, TM_MBUF_Q5_SIZE},
/* 11 */{&tvUserBufQ5ListPtr, TM_MBUF_Q5_SIZE},
/* 12 */{&tvUserBufQ5ListPtr, TM_MBUF_Q5_SIZE},
/* 13 */{&tvUserBufQ5ListPtr, TM_MBUF_Q5_SIZE},
/* 14 */{&tvUserBufQ5ListPtr, TM_MBUF_Q5_SIZE},
/* 15 */{&tvUserBufQ5ListPtr, TM_MBUF_Q5_SIZE},
/* 16 */{&tvUserBufQ6ListPtr, TM_MBUF_Q6_SIZE},
/* 17 */{&tvUserBufQ6ListPtr, TM_MBUF_Q6_SIZE},
/* 18 */{&tvUserBufQ6ListPtr, TM_MBUF_Q6_SIZE},
/* 19 */{&tvUserBufQ6ListPtr, TM_MBUF_Q6_SIZE},
/* 20 */{&tvUserBufQ6ListPtr, TM_MBUF_Q6_SIZE},
/* 21 */{&tvUserBufQ6ListPtr, TM_MBUF_Q6_SIZE},
/* 22 */{&tvUserBufQ6ListPtr, TM_MBUF_Q6_SIZE},
/* 23 */{&tvUserBufQ6ListPtr, TM_MBUF_Q6_SIZE},
/* 24 */{&tvUserBufQ6ListPtr, TM_MBUF_Q6_SIZE},
/* 25 */{&tvUserBufQ6ListPtr, TM_MBUF_Q6_SIZE},
/* 26 */{&tvUserBufQ6ListPtr, TM_MBUF_Q6_SIZE},
/* 27 */{&tvUserBufQ6ListPtr, TM_MBUF_Q6_SIZE},
/* 28 */{&tvUserBufQ6ListPtr, TM_MBUF_Q6_SIZE},
/* 29 */{&tvUserBufQ6ListPtr, TM_MBUF_Q6_SIZE},
/* 30 */{&tvUserBufQ6ListPtr, TM_MBUF_Q6_SIZE},
/* 31 */{&tvUserBufQ6ListPtr, TM_MBUF_Q6_SIZE}
};


void tfMallocInit (void)
{
    if (tvMallocInitialized == TM_8BIT_ZERO)
    {
/* tfMallocIniit not called yet */
        tvMallocInitialized = TM_8BIT_YES;
/*
 * Keep track of malloced, and freed blocks
 */
#ifdef TM_ERROR_CHECKING
        tvMallocCount = TM_L(0);
        tvFreeCount = TM_L(0);
#endif /* TM_ERROR_CHECKING */
    
/*
 * Raw Memory Queues
 */
        tvUserBufQ0ListPtr = TM_RAW_MEMORY_NULL_PTR;
        tvUserBufQ1ListPtr = TM_RAW_MEMORY_NULL_PTR;
        tvUserBufQ2ListPtr = TM_RAW_MEMORY_NULL_PTR;
        tvUserBufQ3ListPtr = TM_RAW_MEMORY_NULL_PTR;
        tvUserBufQ4ListPtr = TM_RAW_MEMORY_NULL_PTR;
        tvUserBufQ5ListPtr = TM_RAW_MEMORY_NULL_PTR;
        tvUserBufQ6ListPtr = TM_RAW_MEMORY_NULL_PTR;

/*
 * Malloc lock
 */
#ifdef TM_LOCK_NEEDED
        tm_bzero((ttVoidPtr)&tvMallocLockEntry, sizeof(ttLockEntry));
#endif /* TM_LOCK_NEEDED */
    }

}

ttVoidPtr tfMalloc(unsigned int size)
{
    ttVoidPtr         retPtr;
    ttRawMemoryPtrPtr mallocQueuePtrPtr;
    unsigned          roundedSize;
    int               lookupIndex;

    if (tvMallocInitialized == TM_8BIT_ZERO)
    {
/* tfMallocInit() not called yet */
        tfMallocInit();
    }
    retPtr = (ttVoidPtr)0;
/* Round up to a multiple of 4 (TM_ROUND_SIZE+1) bytes */
    size = (unsigned)( ( size + TM_ROUND_SIZE ) & TM_ROUND_MASK_SIZE );
/* Determine which memory queue to get the block from */
    if (size <= TM_MBUF_Q0_SIZE)
    {
        roundedSize = TM_MBUF_Q0_SIZE;
        mallocQueuePtrPtr = &tvUserBufQ0ListPtr;
    }
    else
    {
        lookupIndex = (unsigned int)( (size - 1) >> TM_MALLOC_SHIFT );
        if (lookupIndex < TM_MALLOC_LOOKUP_MAX)
        {
/* size within block sizes that we manage in our queues */
            roundedSize = tlMallocLookup[lookupIndex].malRoundedSize;
            mallocQueuePtrPtr = tlMallocLookup[lookupIndex].malQueuePtrPtr;
        }
        else
        {
/* Bigger than we keep track of so get it from the kernel/OS */
            mallocQueuePtrPtr = TM_RAW_MEMORY_NULL_PTRPTR;
            roundedSize = (unsigned int)size;
        }
    }
#ifdef TM_ERROR_CHECKING
/* LOCK the malloc queues */
    tm_call_lock_wait(&tvMallocLockEntry);
    tvMallocCount++;
#endif /* TM_ERROR_CHECKING */
    if (mallocQueuePtrPtr != (ttRawMemoryPtrPtr)0)
    {
#ifndef TM_ERROR_CHECKING
/* LOCK the malloc queues */
        tm_call_lock_wait(&tvMallocLockEntry);
#endif /* TM_ERROR_CHECKING */
        retPtr = (ttVoidPtr)(*mallocQueuePtrPtr);
        if (retPtr != TM_RAW_MEMORY_NULL_PTR)
        {
            *mallocQueuePtrPtr = ((ttRawMemoryPtr)retPtr)->rawNextPtr;
            ((ttRawMemoryPtr)retPtr)->rawNextPtr = TM_RAW_MEMORY_NULL_PTR;
        }
#ifndef TM_ERROR_CHECKING
/* UNLOCK the malloc queues */
        tm_call_unlock(&tvMallocLockEntry);
#endif /* TM_ERROR_CHECKING */
    }
#ifdef TM_ERROR_CHECKING
/* UNLOCK the malloc queues */
    tm_call_unlock(&tvMallocLockEntry);
    tvMallocCount++;
#endif /* TM_ERROR_CHECKING */
    if ( retPtr == (ttVoidPtr)0 )
    {
/* Get it from the kernel */
        retPtr = (ttVoidPtr)tm_kernel_malloc(  (unsigned int)(roundedSize
                                              + sizeof(tt32Bit)) );
        if ( retPtr != (ttVoidPtr)0 )
        {
/* 
 * Put the size in the first 32 bits of the memory block
 * and move the pointer
 */
            *((tt32BitPtr)retPtr) = (tt32Bit)roundedSize;
            retPtr = (tt8BitPtr)retPtr + sizeof(tt32Bit);
        }
    }
    return(retPtr);
}

/* Free a block allocated by `malloc', `realloc' or `calloc'.  */
void tfFree(ttVoidPtr userPtr)
{
    tt32BitPtr           sizePtr;
    ttRawMemoryPtrPtr    mallocQueuePtrPtr;

    if ( userPtr != (ttVoidPtr)0 )
    {
/* Point to size of the block */
        sizePtr = (tt32BitPtr)userPtr;
        sizePtr--;
        switch (*sizePtr)
        {
            case TM_MBUF_Q0_SIZE:
                mallocQueuePtrPtr = &tvUserBufQ0ListPtr;
                break;
            case TM_MBUF_Q1_SIZE:
                mallocQueuePtrPtr = &tvUserBufQ1ListPtr;
                break;
            case TM_MBUF_Q2_SIZE:
                mallocQueuePtrPtr = &tvUserBufQ2ListPtr;
                break;
            case TM_MBUF_Q3_SIZE:
                mallocQueuePtrPtr = &tvUserBufQ3ListPtr;
                break;
            case TM_MBUF_Q4_SIZE:
                mallocQueuePtrPtr = &tvUserBufQ4ListPtr;
                break;
            case TM_MBUF_Q5_SIZE:
                mallocQueuePtrPtr = &tvUserBufQ5ListPtr;
                break;
            case TM_MBUF_Q6_SIZE:
                mallocQueuePtrPtr = &tvUserBufQ6ListPtr;
                break;
            default:
/* Bigger than we keep track of so give it back to the kernel/OS */
                mallocQueuePtrPtr = TM_RAW_MEMORY_NULL_PTRPTR;
                tm_kernel_free(sizePtr);
                break;
        }
#ifdef TM_ERROR_CHECKING
/* LOCK the malloc queues */
        tm_call_lock_wait(&tvMallocLockEntry);
        tvFreeCount++;
#endif /* TM_ERROR_CHECKING */
/* If we have a queue it was NOT freed by the Kernel */
        if (mallocQueuePtrPtr != TM_RAW_MEMORY_NULL_PTRPTR)
        {
#ifndef TM_ERROR_CHECKING
/* LOCK the malloc queues */
            tm_call_lock_wait(&tvMallocLockEntry);
#endif /* TM_ERROR_CHECKING */
/* Put it to the head of the queue */
            ((ttRawMemoryPtr)userPtr)->rawNextPtr = *mallocQueuePtrPtr;
            *mallocQueuePtrPtr=(ttRawMemoryPtr)userPtr;
#ifndef TM_ERROR_CHECKING
/* UNLOCK the malloc queues */
            tm_call_unlock(&tvMallocLockEntry);
#endif /* TM_ERROR_CHECKING */
        }
#ifdef TM_ERROR_CHECKING
/* UNLOCK the malloc queues */
        tm_call_unlock(&tvMallocLockEntry);
#endif /* TM_ERROR_CHECKING */
    }
    return;
}
#else /* !USE_SHEAP */
/* Suppress PC-LINT compile error for unused header files */
#ifdef TM_LINT
LINT_UNUSED_HEADER
#endif/*TM_LINT*/
int tvMallocDummy = 0;
#endif /* USE_SHEAP */
