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
*  Task/Module Name    : HEAP Memory Manager Common
*  File Name           : dlcommon.c
*  Author              : Mans Rullgard
*  Originated          : 01/2007
*
*  Description         :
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
#include "netfrontdebug.h"

/* Intramodule includes*/
#include "nfdlheap.h"
#include "nfdlcommon.h"
#include "nfdlbucket.h"
#include "nfdlmalloc.h"
#include "nfdlheapstats.h"

#ifdef NF_DLM_HEAP_USED

#ifdef NF_DEBUG
    #define NF_DBG(params)  NF_DLM_DBG(params)
#else
    #define NF_DBG(params)
#endif


#define MALLOC_POISON_FREE 0x5a
#define MALLOC_POISON_USED 0x5c

#ifdef MALLOC_POISON
#define POISON(p, val)                          \
    do {                                        \
        size_t size = APIMemsize(p);            \
        memset((p), (val), size);               \
    } while(0)
#else
#define POISON(p, val)
#endif

#define MALLOC_GUARD_HEAD 0xcafebabe
#define MALLOC_GUARD_TAIL HEAP_SANITY_CONST_4B


#ifdef HEAP_EXTRA_SANITY
#define DLMEM_ASSERT(x)                                     \
    do {                                                    \
        if (!(x)) {                                         \
            NF_ERROR_DBG(("dlbucket.c: DLMEM_ASSERT failed"));   \
            ERR_HOLD_DEBUGGER();                            \
        }                                                   \
    }while(0)
#else
#define DLMEM_ASSERT(x)
#endif /*HEAP_EXTRA_SANITY*/

#define DLMEM_ASSERT_PTR(p, c)                       \
    DLMEM_ASSERT(                                    \
        (p) == NULL ||                               \
        (((ULONG)(p) & 3uL) == 0uL) &&               \
        ((char*)(p) >= (char*)(c)->memory_base) &&   \
        ((char*)(p) < (char*)(c)->memory_end)        \
    )

/* copied from dlmalloc.c MUST NOT BE MODIFIED!*/
struct malloc_chunk {
    size_t               prev_foot;  /* Size of previous chunk (if free).  */
    size_t               head;       /* Size and inuse bits. */
};

typedef struct malloc_chunk* mchunkptr;

#define PINUSE_BIT          1u
#define CINUSE_BIT          2u
#define INUSE_BITS          (PINUSE_BIT|CINUSE_BIT)

#define mem2chunk(mem)      ((mchunkptr)((char*)(mem) - (2u*sizeof(size_t))))
#define cinuse(p)           ((p)->head & CINUSE_BIT)
#define pinuse(p)           ((p)->head & PINUSE_BIT)
#define chunksize(p)        ((p)->head & (~(INUSE_BITS)))
/* end of copy from dlmalloc.c */


/*align pointer according MALLOC_ALIGNMENT setting*/
#define PTR_ALIGNMENT(p) /*lint -e(923)*/((ULONG)(p) & (MALLOC_ALIGNMENT-1u))

/*calculate offset of pointer to base pointer*/
#define PTR_OFFSET(p, base) (((ULONG)((char*)p-(char*)base))/MALLOC_ALIGNMENT)

/*calculate index to a 32bit segment within bitfield map*/
#define TYPE_INDEX(p, base) (PTR_OFFSET(p, base) / (8u*sizeof(ULONG))) /*which byte in memory map bitfield holds current address type bit*/

/*calculate bit position within a 32bit segment in  bitfield map*/
#define TYPE_BIT(p, base) ((UBYTE)(31u - (PTR_OFFSET(p, base) & ((8u*sizeof(ULONG)) - 1u))))

/*make up pointer from base pointer and index/bit combination within bitfield map*/
#define MKPTR(index, bit, base) ((void*)((char*)base + ((index)*8u*sizeof(ULONG) + 31u - (bit)) * MALLOC_ALIGNMENT))
#define IS_BUCKET(p, ctx) (GetMallocType(p, ctx) == ALLOC_TYPE_NON_DL)

#define LSB_SET(v) ((v) & -(v))

static size_t BucketSize(struct mem_bucket *mb);
static void SetMallocType(void *ptr, ULONG type, DL_HEAP_CONTEXT *ctx);
static ULONG GetMallocType(void *ptr, DL_HEAP_CONTEXT *ctx);
static ULONG GetOneBit(unsigned long v);
static void *BucketMalloc(size_t size, DL_HEAP_CONTEXT *ctx, USHORT client_id);
static struct mem_bucket *FindBucket(void *ptr, DL_HEAP_CONTEXT *ctx);
static void BucketFree(void *ptr, DL_HEAP_CONTEXT * ctx);



/*******************************************************************************
 *
 *  Function Name : SetMallocType
 *
 *  Description   : Function to store allocation type based on pointer
 *
 *  Parameters    : ptr - pointer to memory chunk
 *                : type - ALLOC_TYPE_NON_DL if address is within bucket area
 *                :        ALLOC_TYPE_DL if address is NOT within bucket area
 *                : ctx - context handle. Identifies proper heap etc.
 *
 *  Returns       :
 *
 ******************************************************************************/
static void SetMallocType(void *ptr, ULONG type, DL_HEAP_CONTEXT *ctx)
{
    if (!ptr)
        return;

    if(!PTR_ALIGNMENT(ptr))
    {
        ULONG indx = TYPE_INDEX(ptr, ctx->memory_base);
        ULONG bit = TYPE_BIT(ptr, ctx->memory_base);

        if(type == ALLOC_TYPE_DL)
        {
            ctx->p_bucket->p_malloc_types[indx] |=  1uL << bit;
        }
        else
        {
            ctx->p_bucket->p_malloc_types[indx] &= ~(1uL << bit);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : GetMallocType
 *
 *  Description   : Function to read allocation type based on pointer
 *
 *  Parameters    : ptr - pointer to memory chunk
 *
 *  Returns       : ALLOC_TYPE_NON_DL if address is within bucket area
 *                : ALLOC_TYPE_DL if address is NOT within bucket area
 *
 ******************************************************************************/
static ULONG GetMallocType(void *ptr, DL_HEAP_CONTEXT *ctx)
{
    ULONG type = ALLOC_TYPE_DL;

    if(ptr != NULL)
    {
        if (PTR_ALIGNMENT(ptr)) /*any address not 8B aligned is bucketed*/
        {
            type = ALLOC_TYPE_NON_DL;
        }
        else
        {
            ULONG indx = TYPE_INDEX(ptr, ctx->memory_base);
            UBYTE bit = TYPE_BIT(ptr, ctx->memory_base);
            type = !(ctx->p_bucket->p_malloc_types[indx] & (1uL << bit));
        }
    }

    return type;
}

/*******************************************************************************
 *
 *  Function Name : GetOneBit
 *
 *  Description   : Function to find first set bit in 32bit number.
 *
 *  Parameters    : v - vector to search in
  *
 *  Returns       : index of first bit set
 *
 ******************************************************************************/
static ULONG GetOneBit(unsigned long v)
{
    ULONG num = 0u;

    static const ULONG bit_num[9] = {
      /*0   1   2   3   4   5   6   7   8 */
        0u, 0u, 1u, 0u, 2u, 0u, 0u, 0u, 3u,
    };
    unsigned long bit = LSB_SET(v);

    if(bit > 0xffffu)
    {
        num += 16u;
        bit >>= 16u;
    }
    if(bit > 0xffu)
    {
        num += 8u;
        bit >>= 8u;
    }
    if(bit > 0xfu)
    {
        num += 4u;
        bit >>= 4u;
    }

    num += bit_num[bit];

    return num;

}

/*******************************************************************************
 *
 *  Function Name : BucketMalloc
 *
 *  Description   : Function to allocate a chunk of memory at a given size from bucket.
 *
 *  Parameters    : client_id - client identification
 *                : size - Size in bytes of desired memory block
 *                : ctx - context handle. Identifies proper heap etc.
 *
 *  Returns       : Pointer to memory block allocated
 *
 ******************************************************************************/
static void *BucketMalloc(size_t size, DL_HEAP_CONTEXT *ctx, USHORT client_id)
{
    size_t slot_size = ALIGN(size, BUCKET_GRANULARITY);
    ULONG bnum = BUCKET_NUMBER(slot_size);
    struct mem_bucket *top = &(ctx->p_bucket->p_malloc_buckets[bnum]);
    void *ptr = NULL;
#ifdef HEAP_STATS_COLLECT
    HEAP_STAT_PARAMS alloc_params={0};
#endif


#ifdef HEAP_STATS_COLLECT
    alloc_params.client_id = client_id;
    alloc_params.size = slot_size;
#ifdef HEAP_STATS_EXTRA_DETAILED
    /*record band index of the slot size*/
    alloc_params.band_idx = HeapGetStatsBandIndex(slot_size);
#endif /*HEAP_STATS_EXTRA_DETAILED*/
#endif /*HEAP_STATS_COLLECT*/

    if(top->next != NULL)
    {
        struct mem_bucket *mb = top->next;
        ULONG block = GetOneBit(mb->free);


#ifdef HEAP_EXTRA_SANITY
        if(mb->sanity!= HEAP_SANITY_CONST_4B)
        {
            HEAP_MGR_DBG((LOG_ERROR, __FILE__, __LINE__, "BucketMalloc", "BucketMalloc: Sanity test fail - marker"));
            ERR_HOLD_DEBUGGER();
            mb = NULL;
        }
#endif

        ptr = (char*)(mb + 1u) + (block * slot_size);
        mb->free ^= 1uL << block;

#ifdef HEAP_STATS_COLLECT
        mb->client_ids[block] = client_id; /*record client ID*/
        mb->item_size = (USHORT)slot_size; /*bucket item will never be larger that 64k*/

        if(mb->item_size > (NUM_BUCKETS * sizeof(ULONG)))
        {
            HEAP_MGR_DBG((LOG_ERROR, __FILE__, __LINE__, "BucketMalloc", "BucketMalloc: Sanity test fail - size"));
            ERR_HOLD_DEBUGGER();
            mb = NULL;
        }
#ifdef HEAP_STATS_EXTRA_BUCKET_ANALYSIS
        HeapCollectBucketStatsMalloc(~(mb->free) /*inverted bit meaning*/, (USHORT)bnum, ctx->p_stats);
#endif /*HEAP_STATS_EXTRA_BUCKET_ANALYSIS*/
#endif /*HEAP_STATS_COLLECT*/

        if(!mb->free){
            top->next = mb->next;
            if(top->next)
            {
                top->next->prev = top;
            }
            mb->next = NULL;
            mb->prev = top;
        }
    }
    else
    {
        size_t bucket_size = sizeof(struct mem_bucket) + (SLOTS_PER_BUCKET * slot_size);
        struct mem_bucket *mb = mspace_malloc(ctx->mspace_ctx, bucket_size);
        if(mb != NULL)
        {
            /*mark new bucket allocation as normal*/
            SetMallocType(mb, ALLOC_TYPE_DL, ctx);
#ifdef HEAP_EXTRA_SANITY
            mb->sanity = HEAP_SANITY_CONST_4B;
#endif
            ptr = mb + 1u;
            mb->free = (~1uL) & BUCKET_FREE_MASK;
            mb->next = NULL;
            mb->prev = top;
            top->next = mb;

#ifdef HEAP_STATS_COLLECT
            mb->client_ids[0] = client_id; /*record client ID*/
            mb->item_size = (USHORT)slot_size; /*bucket item will never be larger that 64k*/
            if(mb->item_size > (NUM_BUCKETS * sizeof(ULONG)))
            {
                HEAP_MGR_DBG((LOG_ERROR, __FILE__, __LINE__, "BucketMalloc", "BucketMalloc: Sanity test fail - size"));
                ERR_HOLD_DEBUGGER();
            }
#ifdef HEAP_STATS_EXTRA_DETAILED
            /*record band index for bucket*/
            mb->band_idx = alloc_params.band_idx;
#endif /*HEAP_STATS_EXTRA_DETAILED*/

#ifdef HEAP_STATS_EXTRA_BUCKET_ANALYSIS
            HeapCollectBucketStatsNewBucket((USHORT)bnum, ctx->p_stats); /*new bucket was allocated*/
            HeapCollectBucketStatsMalloc(~(mb->free) /*inverted bit meaning*/, (USHORT)bnum, ctx->p_stats); /*bucket item*/
#endif /*HEAP_STATS_EXTRA_BUCKET_ANALYSIS*/
#endif /*HEAP_STATS_COLLECT*/

        }
    }

#ifdef HEAP_STATS_COLLECT
    if(ptr != NULL)
    {
        HeapCollectStatsMalloc(&alloc_params, ctx->p_stats);

    }
#endif /*HEAP_STATS_COLLECT*/

    return ptr;
}

/*******************************************************************************
 *
 *  Function Name : FindBucket
 *
 *  Description   : Function to find bucket header based on pointer within bucket memory
 *
 *  Parameters    : ptr - pointer into bucket area
 *
 *  Returns       : pointer to bucket header. If sanity testing fails, NULL is returned
 *
 ******************************************************************************/
static struct mem_bucket *FindBucket(void *ptr, DL_HEAP_CONTEXT *ctx)
{
    ULONG indx = TYPE_INDEX(ptr, ctx->memory_base);
    UBYTE bit = TYPE_BIT(ptr, ctx->memory_base);
    ULONG typebits = ctx->p_bucket->p_malloc_types[indx];
    ULONG onebit;
    struct mem_bucket *mb;

    /*mask lower bits than we r interested in*/
    typebits &= ~(0uL) << bit;
    /*locate lowest set bit in bitfield*/
    onebit = LSB_SET(typebits);

    if(typebits == 0uL)

    {
        while(indx > 0uL)
        {
            indx--;
            if(ctx->p_bucket->p_malloc_types[indx])
            {
                onebit = LSB_SET(ctx->p_bucket->p_malloc_types[indx]);
                break;
            }
        }
    }

    mb = MKPTR(indx, GetOneBit(onebit), ctx->memory_base);

#ifdef HEAP_EXTRA_SANITY
    if(((void *)mb) < ctx->memory_base)
    {
        HEAP_MGR_DBG((LOG_ERROR, __FILE__, __LINE__, "FindBucket", "FindBucket: Sanity test fail - address"));
        ERR_HOLD_DEBUGGER();
        mb = NULL;
    }

    if(mb->sanity!= HEAP_SANITY_CONST_4B)
    {
        HEAP_MGR_DBG((LOG_ERROR, __FILE__, __LINE__, "FindBucket", "FindBucket: Sanity test fail - marker"));
        ERR_HOLD_DEBUGGER();
        mb = NULL;
    }

    /*check item whether fits into bucket address range*/
    {
        char *ptr_end = (char *)mb + chunksize(mem2chunk(mb));
        if((((void *)(mb + 1u)) > ptr)||(ptr_end < (char *)ptr))
        {
            struct mem_bucket *kokot;
            HEAP_MGR_DBG((LOG_ERROR, __FILE__, __LINE__, "FindBucket", "FindBucket: Sanity test fail - address"));
            ERR_HOLD_DEBUGGER();
        }
    }

    /*check whether address points to start of item within bucket*/
    {
         ULONG block = ((ULONG)((char *)ptr - (char *)(mb + 1u)))/BucketSize(mb);
         void *ptr2 = (char*)(mb + 1u) + (block * BucketSize(mb));
        /*check item whether address is beginning of item*/
        if(ptr != ptr2)
        {
            HEAP_MGR_DBG((LOG_ERROR, __FILE__, __LINE__, "FindBucket", "FindBucket: Sanity test fail - address"));
            ERR_HOLD_DEBUGGER();
        }
    }

#endif /*HEAP_EXTRA_SANITY*/

    return mb;
}

/*******************************************************************************
 *
 *  Function Name : BucketSize
 *
 *  Description   : Function to get size of a chunk of memory within bucket.
 *
 *  Parameters    : mb - pointer to bucket header
 *
 *  Returns       : size of bucket. Invalid pointer returns 0.
 *
 ******************************************************************************/
static size_t BucketSize(struct mem_bucket *mb)
{
    size_t bsize = 0u;
    if(mb != NULL)
    {
        struct malloc_chunk *mch = mem2chunk(mb);
        bsize = (chunksize(mch) - sizeof(*mb)) / SLOTS_PER_BUCKET;
        if (bsize > (NUM_BUCKETS * sizeof(ULONG)))
        {
            NF_DBG(("BucketSize: Sanity test fail - size"));
#if 0
            ERR_HOLD_DEBUGGER();
#endif
        }
    }

    return bsize;
}

/*******************************************************************************
 *
 *  Function Name : BucketFree
 *
 *  Description   : Function to free a chunk of memory.
 *
 *  Parameters    : ptr - Pointer to start of memory block
 *                : ctx - context handle. Identifies proper heap etc.
 *
 *  Returns       : NA
 *
 ******************************************************************************/
static void BucketFree(void *ptr, DL_HEAP_CONTEXT * ctx)
{

    struct mem_bucket *mb = FindBucket(ptr, ctx);
    ULONG bsize = BucketSize(mb);
    ULONG block = ((ULONG)((char *)ptr - (char *)(mb + 1u))) / bsize;

#ifdef HEAP_STATS_COLLECT
    HEAP_STAT_PARAMS alloc_params={0};
#ifdef HEAP_STATS_EXTRA_BUCKET_ANALYSIS
    USHORT bnum = (USHORT)BUCKET_NUMBER(mb->item_size);
#endif /*HEAP_STATS_EXTRA_BUCKET_ANALYSIS*/
#endif /*HEAP_STATS_COLLECT*/

    /*critical path if FindBucket fails*/
    if(mb == NULL)
    {
        return;
    }

#ifdef HEAP_STATS_COLLECT
    alloc_params.client_id = mb->client_ids[block];
    alloc_params.size = mb->item_size;
#ifdef HEAP_STATS_EXTRA_DETAILED
    /*record band index of the original size*/
    alloc_params.band_idx = mb->band_idx;
#endif /*HEAP_STATS_EXTRA_DETAILED*/
#endif /*HEAP_STATS_COLLECT*/

    /*check whether bucket is full. If so, it must be linked back to list of available buckets again.*/
    if(!mb->free)
    {
        struct mem_bucket *top = mb->prev;

        mb->next = top->next;
        mb->prev = top;
        if(top->next)
        {
            top->next->prev = mb;
        }
        top->next = mb;
    }

#ifdef HEAP_EXTRA_SANITY
    if(mb->free & (1uL << block))
    {
        HEAP_MGR_DBG((LOG_ERROR, __FILE__, __LINE__, "BucketFree", "Block already freed."));
        ERR_HOLD_DEBUGGER();
    }
#endif /*HEAP_EXTRA_SANITY*/

    mb->free |= 1uL << block;

#ifdef HEAP_STATS_EXTRA_BUCKET_ANALYSIS
    HeapCollectBucketStatsFree(~(mb->free) /*inverted bit meaning*/,(USHORT)bnum, ctx->p_stats);
#endif /*HEAP_STATS_EXTRA_BUCKET_ANALYSIS*/


    if(mb->free == BUCKET_FREE_MASK)
    {
        if(mb->next)
        {
            mb->next->prev = mb->prev;
        }
        if(mb->prev)
        {
            mb->prev->next = mb->next;
        }

#ifdef HEAP_EXTRA_SANITY
        /*mark memory area as already freed*/
        mb->sanity= ~HEAP_SANITY_CONST_4B;
#endif


        mspace_free(ctx->mspace_ctx, mb);

#if defined(HEAP_STATS_EXTRA_BUCKET_ANALYSIS)
        HeapCollectBucketStatsDiscardBucket((USHORT)bnum, ctx->p_stats);
#endif /*defined(HEAP_STATS_EXTRA_BUCKET_ANALYSIS)*/

        SetMallocType(mb, ALLOC_TYPE_NON_DL, ctx);
    }

#ifdef HEAP_STATS_COLLECT
    HeapCollectStatsFree(&alloc_params, ctx->p_stats);
#endif /*HEAP_STATS_COLLECT*/
}


/*******************************************************************************
 *
 *  Function Name : DlHeapClientMallocBucket
 *
 *  Description   : Function to allocate a chunk of memory at a given size.
 *
 *  Parameters    : client_id - client identification
 *                : size - Size in bytes of desired memory block
 *                : ctx - context handle. Identifies proper heap etc.
 *
 *  Returns       : Pointer to memory block allocated
 *
 ******************************************************************************/

void *DlHeapClientMallocBucket(USHORT client_id, size_t size, DL_HEAP_CONTEXT * ctx)
{
    void* result = NULL;

#ifdef MALLOC_GUARD
    size += 8u;
#endif


    if(size > 0u)
    {
        if(size > BUCKET_LIMIT)
        {
#ifdef HEAP_STATS_COLLECT
            /*use DlHeapMallocWrap as it contains wrapper for extra data inclusion into memory chunk*/
            result = DlHeapMallocWrap(client_id, size, ctx);
#else /*HEAP_STATS_COLLECT*/
            /*use rather direct call to DL allocator*/
            result = mspace_malloc(ctx->mspace_ctx, size);
#endif /*HEAP_STATS_COLLECT*/

            if(result != NULL)
            {
                SetMallocType(result, ALLOC_TYPE_DL, ctx);
            }

        }
        else
        {
            result = BucketMalloc(size, ctx, client_id);
            if(result != NULL)
            {
                /*mark allocation within bucket as ALLOC_TYPE_NON_DL*/
                SetMallocType(result, ALLOC_TYPE_NON_DL, ctx);
            }
        }
    }



#ifdef MALLOC_GUARD
    if(result)
    {
        ULONG *p = result;
        result = ++p;
        size = DlHeapMemsizeBucket(p, ctx);
        p[-1] = MALLOC_GUARD_HEAD;
        p[size / 4u] = MALLOC_GUARD_TAIL;
    }
#endif

    POISON(result, MALLOC_POISON_USED);

    return result;
}

/*******************************************************************************
 *
 *  Function Name : DlHeapFreeBucket
 *
 *  Description   : Function to free a chunk of memory previously allocated with
 *                : DlHeapClientMallocBucket().
 *
 *  Parameters    : ptr - Pointer to start of memory block allocated by APIMalloc()
 *                : ctx - context handle. Identifies proper heap etc.
 *
 *  Changes       : 'ptr' becomes an invalid pointer
 *
 *  Returns       : Nothing
 *
 ******************************************************************************/
void DlHeapFreeBucket(void* ptr, DL_HEAP_CONTEXT * ctx)
{
     DLMEM_ASSERT_PTR(ptr, ctx);

     POISON(ptr, MALLOC_POISON_FREE);

#ifdef MALLOC_GUARD
    if(ptr != NULL)
    {
        ULONG *p = ptr;
        size_t size = DlHeapMemsizeBucket(ptr, ctx);
        DLMEM_ASSERT(p[-1] == MALLOC_GUARD_HEAD);
        DLMEM_ASSERT(p[size / 4] == MALLOC_GUARD_TAIL);
        ptr = p - 1u;
    }
#endif

    if(ptr != NULL)
    {
        if(IS_BUCKET(ptr, ctx))
        {
            BucketFree(ptr, ctx);
        }
        else
        {
#ifdef HEAP_STATS_COLLECT
            /*use DlHeapFreeWrap as it contains wrapper for extra data inclusion into memory chunk*/
            DlHeapFreeWrap(ptr, ctx);
#else /*HEAP_STATS_COLLECT*/
            /*use rather direct call to DL allocator*/
            mspace_free(ctx->mspace_ctx, ptr);
#endif /*HEAP_STATS_COLLECT*/
            SetMallocType(ptr, ALLOC_TYPE_NON_DL, ctx);
        }
    }

}

/*******************************************************************************
 *
 *  Function Name : DlHeapMemsizeBucket
 *
 *  Description   : Function to determine the size of a chunk of memory previously
 *                : allocated with DlHeapClientMallocBucket().
 *
 *  Parameters    : ptr - Pointer to start of memory block allocated by APIMalloc()
 *                : ctx - context handle. Identifies proper heap etc.
 *
 *  Changes       : Nothing
 *
 *  Returns       : Size in bytes of memory pointer to by 'ptr'
 *
 ******************************************************************************/
size_t DlHeapMemsizeBucket(void* ptr, DL_HEAP_CONTEXT * ctx)
{
    size_t size = 0u;

    if(ptr != NULL)
    {

#ifdef MALLOC_GUARD
        ptr = (ULONG *)ptr - 1u;
#endif

        if(IS_BUCKET(ptr, ctx))
        {
            struct mem_bucket *mb = FindBucket(ptr, ctx);
            size = BucketSize(mb);
        }
        else
        {
#ifdef HEAP_STATS_COLLECT
            /*use DlHeapFreeWrap as it contains wrapper for extra data inclusion into memory chunk*/
            size = DlHeapMemsizeWrap(ptr, ctx);
#else /*HEAP_STATS_COLLECT*/
            struct malloc_chunk *mc = (struct malloc_chunk *)((size_t *)ptr - 2u);
            size = chunksize(mc) - sizeof(size_t);
#endif /*HEAP_STATS_COLLECT*/
        }

#ifdef MALLOC_GUARD
        size -= 8u;
#endif
     }

    return size;
}

/*******************************************************************************
 *
 *  Function Name : DlHeapClientReallocBucket
 *
 *  Description   : Function to resize a chunk of memory previously allocated with
 *                : DlHeapClientMallocBucket().  Memory will most likely be physically moved during
 *                : operation. If memory realocation fails the NULL is returned and original memory is not modified
 *
 *  Parameters    : client_id - client identification
 *                : ptr - Pointer to start of memory block allocated by DlHeapClientMallocBucket()
 *                : newsize - Desired size of memory in bytes
 *                : ctx - context handle. Identifies proper heap etc.
 *
 *  Returns       : void* pointer to resized memory block
 *
 ******************************************************************************/
void *DlHeapClientReallocBucket(USHORT client_id, void *ptr, size_t newsize, DL_HEAP_CONTEXT * ctx)
{
        void *result = NULL;

        DLMEM_ASSERT_PTR(ptr, ctx);

#ifndef MALLOC_GUARD

        if((newsize <= BUCKET_LIMIT) || IS_BUCKET(ptr, ctx))
        {
#endif
            result = DlHeapClientMallocBucket(client_id, newsize, ctx);
            if((result != NULL) && (ptr != NULL))
            {
                size_t oldsize = DlHeapMemsizeBucket(ptr, ctx);
                memcpy(result, ptr, (oldsize < newsize)? (oldsize): (newsize));
                DlHeapFreeBucket(ptr, ctx);
            }
#ifndef MALLOC_GUARD
        }
        else
        {
#ifdef HEAP_STATS_COLLECT
            /*use DlHeapFreeWrap as it contains wrapper for extra data inclusion into memory chunk*/
            result = DlHeapReallocWrap(client_id, ptr,newsize, ctx );
#else /*HEAP_STATS_COLLECT*/
            /*use rather direct call to DL allocator*/
            result = mspace_realloc(ctx->mspace_ctx, ptr, newsize);
#endif /*HEAP_STATS_COLLECT*/
            if((result != NULL) && (result != ptr))
            {
                SetMallocType(ptr, ALLOC_TYPE_NON_DL, ctx);
                SetMallocType(result, ALLOC_TYPE_DL, ctx);
            }
        }
#endif

        return result;
}

void DlHeapStats(DL_HEAP_CONTEXT * ctx, size_t * free_mem, size_t * largest_block)
{
    nds_internal_malloc_stats(ctx->mspace_ctx, free_mem, largest_block);
}

#endif /* NF_DLM_HEAP_USED */

