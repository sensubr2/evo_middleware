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
*  Task/Module Name    : HEAP Memory Manager
*  File Name           : dlcommon.h
*  Author              : Igor Kopriva
*  Originated          :
*
*  Description         : DL HEAP header file. Definitions and headers common for Doug-Lea
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   koprivai  $$Date:   Nov 15 2007 18:20:14  $
*
******************************************************************************/
#ifndef DL_COMMON_HEADER_INC
#define DL_COMMON_HEADER_INC

#define NUM_BUCKETS 14u
#define BUCKET_GRANULARITY (sizeof(void *))
#define SLOTS_PER_BUCKET 32u

#define BUCKET_LIMIT (NUM_BUCKETS * BUCKET_GRANULARITY)
#define BUCKET_NUMBER(size) (((size) / (ULONG)BUCKET_GRANULARITY) - (ULONG)1u)
#if SLOTS_PER_BUCKET == 32u
#define BUCKET_FREE_MASK (~(0uL))
#else
#define BUCKET_FREE_MASK (((1uL)<<SLOTS_PER_BUCKET)-1u)
#endif

#define ALLOC_TYPE_DL (0uL)
#define ALLOC_TYPE_NON_DL (1uL)

/* client ids etc put additional load on memory manager footprint therefore can be disabled when not needed*/
#if (defined(HEAP_STATS_COLLECT) || defined(HEAP_EXTRA_SANITY))&& !defined(HEAP_EXTRA_DATA_INCLUDED)
#define HEAP_EXTRA_DATA_INCLUDED
#define HEAP_SANITY_CONST_4B (0xdeadbeefu)
#define HEAP_SANITY_CONST_2B (0xdeadu)
#endif

#define CLIENT_ID_USHORT_TO_UBYTE(a) ((UBYTE)(a&0x00FFu))
#define CLIENT_ID_GET_IF(a) (a&0xF000u)

#define ALIGN(v, a) ((((v)+(a))-1u) & ~((a)-1u))
#define ALIGN_PTR(p, a) /*lint -e(923)*/((void*)ALIGN((ULONG)(p), a))

#define BUCKET_HASH_SIZE(heap_size) (((heap_size/MALLOC_ALIGNMENT) / sizeof(int)) / 8u)

/*forward declaration of structure*/
typedef struct dl_heap_context DL_HEAP_CONTEXT;

/*function pointer types definition*/
typedef void* (*DlHeapClientMalloc_type)(USHORT, size_t, DL_HEAP_CONTEXT *);
typedef void (*DlHeapFree_type)(void*, DL_HEAP_CONTEXT *);
typedef size_t (*DlHeapMemsize_type)(void*, DL_HEAP_CONTEXT *);
typedef void* (*DlHeapClientRealloc_type)(USHORT, void*, size_t, DL_HEAP_CONTEXT *);

typedef BOOLEAN (*DlHeapLock_type)(void);
typedef void (*DlHeapUnlock_type)(void);


/*Structures to hold allocator context information. This is neccessary to manage more that one heap by the same code*/
typedef struct dl_heap_context_buckets
{

    ULONG *p_malloc_types; /*pointer to array where map of memory is stored*/
    struct mem_bucket *p_malloc_buckets; /*pointer to array of bucket linked lists*/
}DL_HEAP_CONTEXT_BUCKETS;

/*IT IS ESSENTIAL TO PUT CORRECT POINTERS IN HERE*/
typedef struct dl_heap_context_fns
{
    DlHeapClientMalloc_type p_malloc; /*pointer to interface function*/
    DlHeapFree_type p_free; /*pointer to interface function*/
    DlHeapMemsize_type p_memsize; /*pointer to interface function*/
    DlHeapClientRealloc_type p_realloc; /*pointer to interface function*/
    DlHeapLock_type p_lock; /*pointer to interface function*/
    DlHeapUnlock_type p_unlock; /*pointer to interface function*/
}DL_HEAP_CONTEXT_FNS;

struct dl_heap_context_stats; /*dummy definition for pointer to DL_HEAP_CONTEXT_STATS. It is redefined in dlheapstats.h*/

struct dl_heap_context
{
    DL_HEAP_CONTEXT_BUCKETS *p_bucket; /*pointer to bucket related info. If no buckets are used shall be NULL*/
    const DL_HEAP_CONTEXT_FNS *p_functions;
    void * mspace_ctx; /*context identifier, required for multiple heaps*/
    void * memory_base; /*beginning of memory to be managed*/
    struct dl_heap_context_stats *p_stats; /*pointer to structures used in statistics - if stats are unsupported should be NULL*/
#ifdef HEAP_EXTRA_SANITY
    void * memory_end; /*end of memory to be managed*/
#endif
};

extern void *DlHeapClientMalloc(USHORT client_id, size_t size, DL_HEAP_CONTEXT * ctx);
extern void DlHeapFree(void* ptr, DL_HEAP_CONTEXT * ctx);
extern size_t DlHeapMemsize(void* ptr, DL_HEAP_CONTEXT * ctx);
extern void *DlHeapClientRealloc(USHORT client_id, void *ptr, size_t newsize, DL_HEAP_CONTEXT * ctx);
extern void *DlHeapClientCalloc(USHORT client_id, size_t size, DL_HEAP_CONTEXT * ctx);
extern void DlHeapConfigureMemory(void * heap_ptr, size_t heap_size, DL_HEAP_CONTEXT *ctx);
extern size_t DlHeapDestroy(DL_HEAP_CONTEXT *ctx);


#endif
