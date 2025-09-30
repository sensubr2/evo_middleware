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
#include <stdlib.h>
#include <string.h>

/* General includes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"

/* NetFront Includes */
#include "nfengine.h"
#include "nfcfg.h"
#include "nfmem.h"

/* Intramodule includes*/
#include "nfdlheap.h"
#include "nfdlcommon.h"
#include "nfdlbucket.h"
#include "nfdlmalloc.h"
#include "nfdlheapstats.h"

#include "netfrontdebug.h"


#ifdef NF_DEBUG
    #define NF_DBG(params)  NF_DLM_DBG(params)
#else
    #define NF_DBG(params)
#endif

#ifdef NF_DLM_HEAP_USED
#define DLWRAP
/*#define DLSTRAIGHT*/

#define NF_DLM_CLIENT_ID (1)
#define BUCKET_HASH_SIZE(heap_size) (((heap_size/MALLOC_ALIGNMENT) / sizeof(int)) / 8u)

static ULONG f_nf_malloc_types[BUCKET_HASH_SIZE(NF_MAX_MEMORY_SIZE)];

static struct mem_bucket f_nf_malloc_buckets[NUM_BUCKETS]; /*array of bucket linked lists*/


/*structure holds context info for buckets because they are supported*/
static DL_HEAP_CONTEXT_BUCKETS f_nf_heap_buckets = {
                                                f_nf_malloc_types, /*pointer to array with bitfield map of allocations*/
                                                f_nf_malloc_buckets, /*pointer to array of bucket linked lists*/
                                             };
/*pointers to correct functions as some heaps might not need buckets. IT IS ESSENTIAL TO PUT CORRECT POINTERS IN HERE*/
static const DL_HEAP_CONTEXT_FNS f_nf_heap_functions = {
                                                        DlHeapClientMallocBucket, /*pointer to malloc*/
                                                        DlHeapFreeBucket, /*pointer to free*/
                                                        DlHeapMemsizeBucket, /*pointer to memsize*/
                                                        DlHeapClientReallocBucket, /*pointer to realloc*/
                                                        NULL, /*pointer to exclusive lock function - if NULL no locks are used*/
                                                        NULL, /*pointer to exclusive unlock function - if NULL no locks are used*/
                                                        };


/*structure holds full context info for api heap*/
static DL_HEAP_CONTEXT f_nf_heap_ctx = {
                                    &f_nf_heap_buckets, /*pointer to bucket context*/
                                    &f_nf_heap_functions, /*pointer to bucket context*/
                                    NULL,/*mspace_ctx*/
                                    NULL, /*memory base, will be defined when initializing*/
                                    NULL, /*no memory stats*/
                                 };


STATUS NFDLHEAP_ConfigureMemory(void* ptr, ULONG size)
{
    STATUS status = ERROR;

    memset(ptr, 0, size);
    memset(&f_nf_malloc_types, 0, sizeof(f_nf_malloc_types));
    memset(&f_nf_malloc_buckets, 0, sizeof(f_nf_malloc_buckets));

    f_nf_heap_ctx.memory_base = NULL;
    f_nf_heap_ctx.mspace_ctx = NULL;
    f_nf_heap_ctx.p_stats = NULL;

    DlHeapConfigureMemory(ptr, size, &f_nf_heap_ctx);

    if (NULL != f_nf_heap_ctx.mspace_ctx)
    {
        NF_DBG(("NFDLHEAP_ConfigureMemory: Memory of size [%d] successfully cofigured", size));
        status = OK;
    }
    else
    {
        NF_DBG(("NFDLHEAP_ConfigureMemory: Memory Configuration Failed"));
    }
    return status;
}

void NFDLHEAP_DestroyMemory(void)
{
    DlHeapDestroy(&f_nf_heap_ctx);
}

void* NFDLHEAP_CustomMalloc(ULONG size)
{
#ifdef DLWRAP
    return (DlHeapClientMalloc(NF_DLM_CLIENT_ID, size, &f_nf_heap_ctx));
#endif
#ifdef DLSTRAIGHT
    return mspace_malloc(f_nf_heap_ctx.mspace_ctx, size);
#endif

}

void NFDLHEAP_CustomFree(void* in_ptr)
{
#ifdef DLWRAP
    DlHeapFreeBucket(in_ptr, &f_nf_heap_ctx);
#endif
#ifdef DLSTRAIGHT
    mspace_free(f_nf_heap_ctx.mspace_ctx, in_ptr);
#endif
}

void* NFDLHEAP_CustomRealloc(void* ptr, ULONG size)
{
    void* new_ptr = NULL;

#ifdef DLWRAP
    if (ptr)
    {
        new_ptr = DlHeapClientReallocBucket(NF_DLM_CLIENT_ID, ptr, size, &f_nf_heap_ctx);
    }
    else
    {
        new_ptr = DlHeapClientMalloc(NF_DLM_CLIENT_ID, size, &f_nf_heap_ctx);
    }
#endif
#ifdef DLSTRAIGHT
    new_ptr = mspace_realloc(f_nf_heap_ctx.mspace_ctx, ptr, size);
#endif

    return new_ptr;
}

void NFDLHEAP_CustomStats(ULONG* free_mem, ULONG* largest_block)
{
    DlHeapStats(&f_nf_heap_ctx, (size_t*)free_mem, (size_t*)largest_block);
}

#endif /* NF_DLM_HEAP_USED */

