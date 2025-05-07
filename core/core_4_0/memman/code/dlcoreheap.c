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
*  Task/Module Name    : HEAP Memory Manager CORE Heap functionality
*  File Name           : dlcoreheap.c
*  Author              : Igor Kopriva
*  Originated          : 03/2008
*
*  Description         : Module to provide CORE Heap specifics for Doug-Lea allocator
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   koprivai  $$Date:   Nov 15 2007 18:20:14  $
*
******************************************************************************/

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"

/* Intermodule includes*/
#include "coretask.h"
#include "dlheap.h"

/* Intramodule includes*/
#include "dlcommon.h"
#include "dlmalloc.h"
#include "dlcoreheap.h"
#include "dlheapstats.h"

#define CORE_HEAP_TAG 0x02 /*tag identifying heap in statistics prints*/


/*local static functions neccessary for vDLMM interface*/
static void DlCoreHeapOutputStats( void );


/*buffer where the memory is allocated from*/
static void *core_malloc_memory[CORE_HEAP_SIZE / sizeof(void*)];

/*pointers to correct functions as some heaps might not need buckets. IT IS ESSENTIAL TO PUT CORRECT POINTERS IN HERE*/
const DL_HEAP_CONTEXT_FNS f_core_heap_functions = {
                                                        DlHeapMallocWrap, /*pointer to malloc*/
                                                        DlHeapFreeWrap, /*pointer to free*/
                                                        DlHeapMemsizeWrap, /*pointer to memsize*/
                                                        DlHeapReallocWrap, /*pointer to realloc*/
                                                        NULL, /*pointer to exclusive lock function - if NULL no locks are used*/
                                                        NULL, /*pointer to exclusive unlock function - if NULL no locks are used*/
                                                        };

#ifdef HEAP_STATS_COLLECT
static DL_HEAP_CONTEXT_STATS f_core_heap_stats = {0};
#endif /*HEAP_STATS_COLLECT*/


/*structure holds full context info for api heap*/
DL_HEAP_CONTEXT f_core_heap_ctx = {
                                    NULL, /*no buckets for core*/
                                    &f_core_heap_functions, /*pointer to bucket context*/
                                    NULL,/*mspace_ctx*/
                                    NULL, /*memory base, will be defined when initializing*/
#ifdef HEAP_STATS_COLLECT
                                    &f_core_heap_stats, /*memory stats*/
#else
                                    NULL, /*pointer to statistics - if null, stats are not supported on the heap*/
#endif /*HEAP_STATS_COLLECT*/
                                 };


/*******************************************************************************
 *
 *  Function Name : DlConfigCoreHeap
 *
 *  Description   : Function to configure and intitialize memory area to manage by DL
 *
 *  Parameters    : NA
 *
 *  Returns       : NA
 *
 ******************************************************************************/
void DlConfigCoreHeap(void)
{
    DlHeapConfigureMemory(core_malloc_memory, CORE_HEAP_SIZE, &f_core_heap_ctx);

#ifdef HEAP_STATS_COLLECT
    /*initialize statistics*/
    HeapStatsInit(f_core_heap_ctx.p_stats, CORE_HEAP_SIZE, CORE_HEAP_TAG, DlCoreHeapOutputStats);
#endif
}


/*******************************************************************************
 *
 *  Function Name : CHIMalloc
 *
 *  Description   : Function to allocate a chunk of memory at a given size.
 *
 *  Parameters    : size - Size in bytes of desired memory block
 *
 *  Changes       :
 *
 *  Returns       : Pointer to memory block allocated
 *
 ******************************************************************************/
void *CHIMalloc(USHORT client_id, size_t size)
{
    return (DlHeapClientMalloc(client_id, size, &f_core_heap_ctx));
}

/*******************************************************************************
 *
 *  Function Name : CHIFree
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
void CHIFree(void* ptr)
{
    DlHeapFree(ptr, &f_core_heap_ctx);
}

/*******************************************************************************
 *
 *  Function Name : CHIMemsize
 *
 *  Description   : Function to determine the size of a chunk of memory previously
 *                : allocated with CHIMemsize().
 *
 *  Parameters    : ptr - Pointer to start of memory block allocated by CHIMalloc()
 *
 *  Changes       : Nothing
 *
 *  Returns       : Size in bytes of memory pointer to by 'ptr'
 *
 ******************************************************************************/
size_t CHIMemsize(void* ptr)
{
    return DlHeapMemsize(ptr, &f_core_heap_ctx);
}

/*******************************************************************************
 *
 *  Function Name : CHIRealloc
 *
 *  Description   : Function to resize a chunk of memory previously allocated with
 *                : CHIMalloc().  Memory will most likely be physically moved during
 *                : operation
 *
 *  Parameters    : ptr - Pointer to start of memory block allocated by CHIMalloc()
 *                : newsize - Desired size of memory in bytes
 *
 *  Changes       : Location of memory block.
 *                : 'ptr' will no longer be a valid pointer
 *
 *  Returns       : void* pointer to resized memory block
 *
 ******************************************************************************/
void *CHIRealloc(USHORT client_id, void *ptr, size_t size)
{
    return DlHeapClientRealloc(client_id, ptr, size, &f_core_heap_ctx);
}

/******************************************************************************
 *
 *  Function Name : CHICalloc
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
void *CHICalloc(USHORT client_id, size_t size)
{
    return DlHeapClientCalloc(client_id, size, &f_core_heap_ctx);
}

/*******************************************************************************
 *
 *  Function Name : DlCoreHeapOutputStats
 *  Description   : Output stats into debug output. Should not be called from
 *                  other than debug task.
 *  Parameters    :
 *
 *  Returns       :
 *
 ******************************************************************************/
static void DlCoreHeapOutputStats( void )
{
#ifdef HEAP_STATS_OUT
    HeapOutputStatsEx(f_core_heap_ctx.p_stats);
#endif /*HEAP_STATS_OUT*/
}

