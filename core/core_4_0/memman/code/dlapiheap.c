/*****************************************************************************
*  Copyright (c) 2007  : NDS ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : DirecTV Core 4.2
*  Task/Module Name    : HEAP Memory Manager API Heap functionality
*  File Name           : dlapiheap.c
*  Author              : Igor Kopriva
*  Originated          : 03/2008
*
*  Description         : Module to provide API Heap specifics for Doug-Lea allocator
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   koprivai  $$Date:   Nov 15 2007 18:20:14  $
*
******************************************************************************/
/* ANSI includes */
#include <assert.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apixdbg.h"

/* Intermodule includes*/
#include "coretask.h"
#include "dlheap.h"
#include "coredbg.h"

/* Intramodule includes*/
#include "dlcommon.h"
#include "dlmalloc.h"
#include "dlapiheap.h"
#include "dlbucket.h"
#include "dlheapstats.h"


#define API_HEAP_TAG 0x01 /*tag identifying heap in statistics prints*/

#ifdef CORE_FUTURE_USE
/*local static functions neccessary for vDLMM interface*/
static BOOLEAN DlApiHeapLock(void);
static void DlApiHeapUnlock(void);
#endif /* CORE_FUTURE_USE */

#ifdef HEAP_STATS_COLLECT
static void DlApiHeapOutputStats( void );
#endif

void *APIClientMalloc(USHORT client_id, size_t size);
void *APIClientRealloc(USHORT client_id, void *ptr, size_t size);
void *APIClientCalloc(USHORT client_id, size_t size);

static void *malloc_memory[API_HEAP_SIZE / sizeof(void*)];
void *malloc_buffer_base = malloc_memory;
void *malloc_buffer_top  = malloc_memory + (API_HEAP_SIZE / ((size_t)sizeof(void *)));

#ifdef HEAP_STATS_COLLECT
static HEAP_MEM_STATS *p_heap_stats;
#endif /* HEAP_STATS_COLLECT */

static ULONG f_malloc_types[BUCKET_HASH_SIZE(API_HEAP_SIZE)]; /*16384B if HEAP size is 1MB*/

static struct mem_bucket f_malloc_buckets[NUM_BUCKETS]; /*array of bucket linked lists*/


/*structure holds context info for buckets because they are supported*/
static DL_HEAP_CONTEXT_BUCKETS f_api_heap_buckets = {
                                                f_malloc_types, /*pointer to array with bitfield map of allocations*/
                                                f_malloc_buckets, /*pointer to array of bucket linked lists*/
                                             };

/*pointers to correct functions as some heaps might not need buckets. IT IS ESSENTIAL TO PUT CORRECT POINTERS IN HERE*/
static const DL_HEAP_CONTEXT_FNS f_api_heap_functions = {
                                                        DlHeapClientMallocBucket, /*pointer to malloc*/
                                                        DlHeapFreeBucket, /*pointer to free*/
                                                        DlHeapMemsizeBucket, /*pointer to memsize*/
                                                        DlHeapClientReallocBucket, /*pointer to realloc*/
                                                        NULL, /*pointer to exclusive lock function - if NULL no locks are used*/
                                                        NULL, /*pointer to exclusive unlock function - if NULL no locks are used*/
                                                        };

#ifdef HEAP_STATS_COLLECT
static DL_HEAP_CONTEXT_STATS f_api_heap_stats = {0};
#endif /*HEAP_STATS_COLLECT*/

/*structure holds full context info for api heap*/
static DL_HEAP_CONTEXT f_api_heap_ctx = {
                                    &f_api_heap_buckets, /*pointer to bucket context*/
                                    &f_api_heap_functions, /*pointer to bucket context*/
                                    NULL,/*mspace_ctx*/
                                    NULL, /*memory base, will be defined when initializing*/
#ifdef HEAP_STATS_COLLECT
                                    &f_api_heap_stats, /*memory stats*/
#else
                                    NULL, /*no memory stats*/
#endif /*HEAP_STATS_COLLECT*/
                                 };


/*******************************************************************************
 *
 *  Function Name : APIMalloc
 *
 *  Description   : Function to allocate a chunk of memory at a given size.
 *
 *  Parameters    : size - Size in bytes of desired memory block
 *
 *  Changes       : If a bucket is used, the subblock list will change, otherwise
 *                : the standard heap will change to reflect the new memory.
 *
 *  Returns       : Pointer to memory block allocated
 *
 ******************************************************************************/
void* APIMalloc(size_t size)
{
    return (DlHeapClientMalloc(API_CLIENT_UNKNOWN, size, &f_api_heap_ctx));
}

void *APIClientMalloc(USHORT client_id, size_t size)
{
    return (DlHeapClientMalloc(client_id, size, &f_api_heap_ctx));
}

/*******************************************************************************
 *
 *  Function Name : APIFree
 *
 *  Description   : Function to free a chunk of memory previously allocated with
 *                : APIMalloc().
 *
 *  Parameters    : ptr - Pointer to start of memory block allocated by APIMalloc()
 *
 *  Changes       : 'ptr' becomes an invalid pointer
 *
 *  Returns       : Nothing
 *
 ******************************************************************************/
void APIFree(void* ptr)
{
   /*   asserts if pointer to memory does not lie in the range   */
	if((ptr >= malloc_buffer_base) && (ptr < malloc_buffer_top))
	{
		DlHeapFree(ptr, &f_api_heap_ctx);
	}
	else
	{
		HEAP_MGR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIFree", "INVALID POINTER TO APIFree ptr = 0x%X",ptr));
	}
}

/*******************************************************************************
 *
 *  Function Name : APIMemsize
 *
 *  Description   : Function to determine the size of a chunk of memory previously
 *                : allocated with APIMemsize().
 *
 *  Parameters    : ptr - Pointer to start of memory block allocated by APIMalloc()
 *
 *  Changes       : Nothing
 *
 *  Returns       : Size in bytes of memory pointer to by 'ptr'
 *
 ******************************************************************************/
size_t APIMemsize(void* ptr)
{
    return DlHeapMemsize(ptr, &f_api_heap_ctx);
}

/*******************************************************************************
 *
 *  Function Name : APIRealloc
 *
 *  Description   : Function to resize a chunk of memory previously allocated with
 *                : APIMalloc().  Memory will most likely be physically moved during
 *                : operation
 *
 *  Parameters    : ptr - Pointer to start of memory block allocated by APIMalloc()
 *                : newsize - Desired size of memory in bytes
 *
 *  Changes       : Location of memory block.
 *                : 'ptr' will no longer be a valid pointer
 *
 *  Returns       : void* pointer to resized memory block
 *
 ******************************************************************************/
void *APIRealloc(void* ptr, size_t newsize)
{
    return DlHeapClientRealloc(API_CLIENT_UNKNOWN, ptr, newsize, &f_api_heap_ctx);
}

void *APIClientRealloc(USHORT client_id, void *ptr, size_t size)
{
    return DlHeapClientRealloc(client_id, ptr, size, &f_api_heap_ctx);
}

/******************************************************************************
 *
 *  Function Name : APIClientCalloc
 *
 *  Description   : Function to allocate a chunk of memory at a given size and
 *                  zero the chunk.
 *
 *  Parameters    : size - Size in bytes of desired memory block
 *                  client_id - ID of client allocating memory
 *
 *  Returns       : Pointer to memory block allocated
 *
 *****************************************************************************/
void *APIClientCalloc(USHORT client_id, size_t size)
{
    return DlHeapClientCalloc(client_id, size, &f_api_heap_ctx);
}


/*******************************************************************************
 *
 *  Function Name : DlConfigApiHeap
 *
 *  Description   : Function to configure and intitialize memory area to manage by DL
 *
 *  Parameters    :
 *
 *  Returns       :
 *
 ******************************************************************************/

void DlConfigApiHeap(void)
{
    DlHeapConfigureMemory(malloc_memory, API_HEAP_SIZE, &f_api_heap_ctx);


#ifdef HEAP_STATS_COLLECT
    /*initialize statistics*/
    HeapStatsInit(f_api_heap_ctx.p_stats, API_HEAP_SIZE, API_HEAP_TAG, DlApiHeapOutputStats);
#endif

}
/* These functions are not used for DOUG LEA MEMORY MANAGER, so commented */
#ifdef CORE_FUTURE_USE
/**************** Optional adaptation's layer functionality ********************/


/*******************************************************************************
 *
 *  Function Name : DlApiHeapLock
 *
 *  Description   : Function to lock heap for exclusive use
 *
 *  Parameters    :
 *
 *  Changes       :
 *
 *  Returns       : TRUE is locked, otherwise FALSE
 *
 ******************************************************************************/
static BOOLEAN DlApiHeapLock(void)
{

    UBYTE err;
    OSSemPend(g_heap_sem, OS_NO_TIMEOUT, &err);
    return((BOOLEAN)(err == 0u));

}

/*******************************************************************************
 *
 *  Function Name : DlApiHeapUnlock
 *
 *  Description   : Function to unlock heap
 *
 *  Parameters    :
 *
 *  Changes       :
 *
 *  Returns       :
 *
 ******************************************************************************/
static void DlApiHeapUnlock(void)
{

    (void)OSSemPost(g_heap_sem);
}

#endif /* CORE_FUTURE_USE */

/*******************************************************************************
 *
 *  Function Name : HeapGetClientStats - NOT REENTRANT
 *  Description   : Adaptation of HeapGetClientStatsEx for API Heap.
 *  Parameters    : client_id - memory size that is allocated
 *                : p_heap_stats pointer to destination structure of stats
 *
 *  Returns       : OK when all is right
 *                  NOT_OK when something failed. p_heap_stats content is invalid!
 *                  ILLEGAL_FEATURE when stats are disabled
 *
 ******************************************************************************/
STATUS HeapClientGetStats (const USHORT client_id, HEAP_MEM_STATS *p_heapStats)
{
#ifdef HEAP_STATS_COLLECT
    return(HeapClientGetStatsEx(client_id, p_heapStats, f_api_heap_ctx.p_stats));
#else
    return(ILLEGAL_FEATURE);
#endif
}

/*******************************************************************************
 *
 *  Function Name : HeapGetStats - NOT REENTRANT
 *  Description   : Get stats
 *  Parameters    : p_heap_stats pointer to destination structure of stats
 *
 *  Returns       : OK when all is right
 *                  NOT_OK when something failed. p_heap_stats content is invalid!
 *
 ******************************************************************************/
STATUS HeapGetStats (HEAP_MEM_STATS *p_heapStats)
{
#ifdef HEAP_STATS_COLLECT
    return(HeapGetStatsEx(p_heapStats, f_api_heap_ctx.p_stats));
#else
        return(ILLEGAL_FEATURE);
#endif
}

#ifdef HEAP_STATS_COLLECT
/*******************************************************************************
 *
 *  Function Name : DlApiHeapOutputStats
 *  Description   : Output stats into debug output. Should not be called from
 *                  other than debug task.
 *  Parameters    :
 *
 *  Returns       :
 *
 ******************************************************************************/
static void DlApiHeapOutputStats( void )
{
#ifdef HEAP_STATS_OUT
    HeapOutputStatsEx(f_api_heap_ctx.p_stats);
#endif /*HEAP_STATS_OUT*/

#ifdef HEAP_STATS_EXTRA_BUCKET_ANALYSIS
    BucketOutputStatsEx(f_api_heap_ctx.p_stats);
#endif /*HEAP_STATS_EXTRA_BUCKET_ANALYSIS*/

}
#endif

/* These functions are added to get heap statistics for DOUG LEA MEMORY MANAGER */
/***************************************************************************************************************
 *
 *  Function Name : APIHeapGetMemStats
 *
 *  Description   : This function allows the application to get the status of the heap memory
 *                              at any particular time. The total free memory currently available and the
 *                              size of the largest block of memory are given in these stats
 *
 *  Parameters    : current_free_mem - pointer to store the currently available free memory
 *                : largest_block_size - pointer to store the largest contiguous memory size
 *  Changes       : size
 *  Returns       :
 *
 ***************************************************************************************************************/
void APIHeapGetMemStats(ULONG *current_free_mem, ULONG *largest_block_size)
{
#ifdef HEAP_STATS_COLLECT
    HeapGetStats (p_heap_stats);
    *current_free_mem = (p_heap_stats->total_free) * (sizeof(void*));
    *largest_block_size = (p_heap_stats->largest_free_block) * (sizeof(void*));/* Largest block size is not supported by DLMM */
#else
    *current_free_mem = 0;
    *largest_block_size = 0;
#endif
}

/**************************************************************************************************************
 *
 *  Function Name : APIHeapGetTotalMemory
 *
 *  Description   : This function allows the application to know the total amount
 *                              of Heap memory that can be dynamically allocated by a request to APIMalloc.
 *
 *  Parameters    : size - pointer to store the maximum available memory in the Heap
 *  Changes       : size
 *  Returns       :
 *
 ***************************************************************************************************************/
void APIHeapGetTotalMemory(ULONG *size)
{
     if(NULL != size)
     {
          *size = HEAPSIZE;
     }
}

