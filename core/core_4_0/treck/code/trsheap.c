/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: Simple heap allocation
 *
 * Filename: trsheap.c
 * Author: Odile
 * Date Created: 7/01/98
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:32  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 

#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"


static tt32BitPtr tfSheapGetFreeListBlock (unsigned size);

/*
 * Simple heap
 */
#ifndef TM_DYNAMIC_CREATE_SHEAP 
static tt32Bit tlSimpleHeap[TM_SHEAP_SIZE/sizeof(tt32Bit)];
#endif /* ! TM_DYNAMIC_CREATE_SHEAP */

/* Create the simple heap. If TM_DYNAMIC_CREATE_SHEAP is #define'd, the
   simple heap is dynamically allocated by the user, otherwise it is
   implemented as a static array. */
tt32BitPtr tfSheapCreate()
{
    tt32BitPtr sheapPtr;

#ifdef TM_DYNAMIC_CREATE_SHEAP 

    sheapPtr = tfKernelSheapCreate(&tvSimpleHeapTotalSize);
    if (sheapPtr == TM_32BIT_NULL_PTR)
    {
#ifdef TM_ERROR_CHECKING
        tfKernelError( "tfSheapCreate",
      "Failed creating simple heap, Try undefining TM_DYNAMIC_CREATE_SHEAP.");
#endif /* TM_ERROR_CHECKING */
/* Severe Error */
        tm_thread_stop;
    }
    if ((((tt32Bit) sheapPtr) & (sizeof(tt32Bit) - 1)) != 0)
    {
#ifdef TM_ERROR_CHECKING
        tfKernelError( "tfSheapCreate",
              "Start of simple heap must be aligned on a 32-bit boundary." );
#endif /* TM_ERROR_CHECKING */
/* Severe Error */
        tm_thread_stop;
    }

#else /* !TM_DYNAMIC_CREATE_SHEAP */
    sheapPtr = tlSimpleHeap;
    if (tvSimpleHeapTotalSize > (tt32Bit)TM_SHEAP_SIZE)
    {
#ifdef TM_ERROR_CHECKING
        tfKernelError( "tfSheapCreate",
      "Static simple heap: tvSimpleHeapTotalSize must be TM_SHEAP_SIZE.");
#endif /* TM_ERROR_CHECKING */
/* Severe Error */
        tm_thread_stop;
    }
#endif /* TM_DYNAMIC_CREATE_SHEAP */
    
    return sheapPtr;
}

/*
 * Allocate a memory block of size from the kernel
 */
/* 
 * Use this function when an RTOS does not provide a heap.
 * Allocate out of the simple heap free list of buffers (previously
 * allocated buffers that are bigger than 4096 (+4) bytes, that have been
 * freed) if available, only if our size is bigger than 4096 (+4). Try
 * and find the best match in that free list.
 * Otherwise, allocate out of a static array and convert to the fixed size
 * buffers that Treck TCP/IP will use. If there is no more buffers in
 * the static array, try and allocate of of the simple heap free list of
 * buffers.
 * Treck will never free 4096(+4) (and under) bytes blocks, instead it
 * reuses somewhere else the buffers that have been allocated here.
 */
void TM_FAR *tfSheapMalloc(unsigned size)
{
    tt32Bit                   oldIndex;
    tt32Bit                   allocSize;
    tt32BitPtr                memoryBlockPtr;
#ifdef TM_ERROR_CHECKING
    ttS32Bit                  rawCountDiff;
#endif /*TM_ERROR_CHECKING */

#ifdef TM_ERROR_CHECKING
    tm_kernel_set_critical;
    rawCountDiff = (   (ttS32Bit)tvGetRawCount
                     - (ttS32Bit)tvFreeRawCount ) & TM_L(0x7fffffff);
    tm_kernel_release_critical;
    if ( rawCountDiff > 200 )
    {
        tfKernelWarning("tfSheapMalloc","Potential Memory Leak");
/*
 * If you get this message you need to check for the following:
 * 1) if you do not use the zero copy API then recv() is being called
 * 2) tfSendCompleteInterface is being called for every TM_USER_BUFFER_LAST
 * 3) if you use tfZeroCopyRecv then tfFreeZeroCopyBuffer is being called
 * 4) if you use tfZeroCopyRecvFrom then tfFreeZeroCopyBuffer is being called
 */
    }
#endif /*TM_ERROR_CHECKING */
    memoryBlockPtr = (tt32BitPtr)0;
    if ( size > (TM_BUF_Q6_SIZE+sizeof(tt32Bit)) )
    {
/*
 * If size is bigger than 4096 (+4), try and find a free buffer from the
 * simple heap list of free buffers (they all have size bigger than
 * 4096 (+4) bytes in that free list). Try and find a best fit.
 */
        memoryBlockPtr = tfSheapGetFreeListBlock(size);
    }
    if (memoryBlockPtr == (tt32BitPtr)0)
/*
 * There is no buffer in the simple heap free list, or the size that we
 * want to allocate is smaller than or equal to 4096(+4) bytes.
 */
    {
        tm_kernel_set_critical;
/* Allocate out of the simple heap */
        oldIndex = tvSimpleHeapIndex;
/* add room (4-bytes) to store the size of the allocated block */
        allocSize = size + sizeof(tt32Bit); /* to store size */
/*
 * Round up the allocated size to a multiple of 4 bytes (size of a Long).
 * Convert number of bytes to number of longs.
 */
        allocSize = (tt32Bit)(allocSize/sizeof(tt32Bit)) + TM_UL(1);
        if (tvSimpleHeapIndex + allocSize >
                tvSimpleHeapTotalSize/(tt32Bit)sizeof(tt32Bit))
        {
            tm_kernel_release_critical;
/*
 * If we did not find any more room in our fixed array, look for a best fit
 * in the free list.
 */
            memoryBlockPtr = tfSheapGetFreeListBlock(size);
#ifdef TM_ERROR_CHECKING
            if (memoryBlockPtr == (tt32BitPtr)0)
            {
                tfKernelError("tfSheapMalloc","Ran out of Simple Heap");
            }
#endif /* TM_ERROR_CHECKING */
        }
        else
        {
            tvSimpleHeapIndex += allocSize;
            tm_kernel_release_critical;
            memoryBlockPtr= 
                (tt32BitPtr) ((tt32Bit) (tt32BitPtr)tvSimpleHeapPtr +
                              (oldIndex * sizeof(tvSimpleHeapPtr[0])));
/* store size */
            *memoryBlockPtr++ = size;

        }
    }
    return ( (void TM_FAR *)memoryBlockPtr );
}


/*
 * Free a memory block of size above 4096(+4) bytes back to the heap
 * The free memory block is put into the simple heap free list of buffers.
 */
void tfSheapFree(void TM_FAR *memoryBlockPtr)
{
    tt32BitPtr firstMemoryBlockPtr;

    tm_call_lock_wait(&tvSimpleHeapLock);
    firstMemoryBlockPtr = tvSimpleHeapFreeListPtr;
    tvSimpleHeapFreeListPtr = (tt32BitPtr)memoryBlockPtr;
    *((tt32BitPtrPtr)memoryBlockPtr) = firstMemoryBlockPtr;
    tm_call_unlock(&tvSimpleHeapLock);
    return;
}

static tt32BitPtr tfSheapGetFreeListBlock( unsigned size )
{
    tt32BitPtr  memoryBlockPtr;
    tt32BitPtr  prevMemoryBlockPtr;
    ttPtrUnion  bestFitMemoryBlockPtr;
    tt32BitPtr  bestFitPrevMemoryBlockPtr;
    tt32Bit     allocSize;
    tt32Bit     bestFitSize;

    bestFitMemoryBlockPtr.u32Ptr = (tt32BitPtr)0; /* return value */
/* Not needed (for compiler warning) */
    bestFitPrevMemoryBlockPtr = (tt32BitPtr)0;
    bestFitSize = TM_UL(0);
    tm_call_lock_wait(&tvSimpleHeapLock);
/*
 * Pointer to first buffer in the free list of buffers of size bigger
 * than 4096(+4) bytes
 */
    memoryBlockPtr = tvSimpleHeapFreeListPtr;
    if ( memoryBlockPtr != (tt32BitPtr)0 )
/*
 * If there is any buffer in the free list of buffers of size bigger
 * than 4096 (+4) bytes
 */
    {
        prevMemoryBlockPtr = (tt32BitPtr)0;
        do
        {
/* Size of current buffer in the simple heap free list */
            allocSize = *(memoryBlockPtr - 1);
            if ( (tt32Bit)size <= allocSize )
/* If size does not exceed current free buffer size */
            {
                if ( (allocSize < bestFitSize) || (bestFitSize == TM_UL(0)) )
/* check whether this is the best fit so far */
                {
                    bestFitSize = allocSize; /* new Best Fit size */
                    bestFitMemoryBlockPtr.u32Ptr = memoryBlockPtr;
                    bestFitPrevMemoryBlockPtr = prevMemoryBlockPtr;
                    if (((tt32Bit) size) == allocSize)
                    {
/* If we match exactly, no need to look any further */
                        break;
                    }
                }
            }
            prevMemoryBlockPtr = memoryBlockPtr;
            memoryBlockPtr     = *((tt32BitPtrPtr)(ttVoidPtr)memoryBlockPtr);
        }
        while (memoryBlockPtr != (tt32BitPtr)0);

        if ( bestFitSize != TM_UL(0) )
        {
            if (bestFitPrevMemoryBlockPtr == (tt32BitPtr)0)
            {
                tvSimpleHeapFreeListPtr = *(bestFitMemoryBlockPtr.u32PtrPtr);
            }
            else
            {
                *((tt32BitPtrPtr)(ttVoidPtr)bestFitPrevMemoryBlockPtr) =
                   *(bestFitMemoryBlockPtr.u32PtrPtr);
            }
        }
    }
    tm_call_unlock(&tvSimpleHeapLock);
    return bestFitMemoryBlockPtr.u32Ptr;
}
