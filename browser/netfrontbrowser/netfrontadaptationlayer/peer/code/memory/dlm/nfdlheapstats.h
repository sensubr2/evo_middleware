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
*  File Name           : heapstats.h
*  Author              : Igor Kopriva
*  Originated          :
*
*  Description         :Internal HEAP header file.
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   koprivai  $$Date:   Nov 15 2007 18:20:14  $
*
******************************************************************************/

#ifndef HEAP_STATS_HEADER_INC
#define HEAP_STATS_HEADER_INC

#ifdef HEAP_STATS_EXTRA_DETAILED

#define HEAP_STATS_BAND_NUMBER 11U
#define HEAP_STATS_BAND_LIST {16U, 32U, 40U, 48U, 56U, 128U, 256U, 512U, 1024U, 2048U, 8192U} /*bands for extra analysis of HEAP memman.*/

#endif

#define HEAP_STATS_MAX_CLIENT_NUMBER (256U)  /*this is maximum size of one-byte indexed array*/

/*********** types *************/

#define ERR_HOLD_DEBUGGER()

#ifdef HEAP_STATS_EXTRA_DETAILED

typedef struct heap_stat_extra_details
{
    ULONG Reqs;
    ULONG Rels;
    ULONG Mem;
    ULONG MemPeak;
    ULONG Padding;
}HEAP_STAT_EXTRA_DETAILS;

#endif /*HEAP_STATS_EXTRA_DETAILED*/

typedef struct heap_stat_details
{
    ULONG Reqs;
    ULONG Rels;
    ULONG Mem;
    ULONG MemPeak;
    ULONG Padding;
    ULONG MaxBlk;

#ifdef HEAP_STATS_EXTRA_DETAILED
    HEAP_STAT_EXTRA_DETAILS band_stats[HEAP_STATS_BAND_NUMBER+1U];
#endif /*HEAP_STATS_EXTRA_DETAILED*/
}HEAP_STAT_DETAILS;

#ifdef HEAP_STATS_EXTRA_BUCKET_ANALYSIS
typedef struct heap_stat_bucket_details
{
    ULONG num_total_alloc; /*how many allocations are buckets*/
    ULONG num_total; /*how many buckets is allocated*/
    ULONG num_half; /*how many buckets is half to quarter empty*/
    ULONG num_quarter; /*how many buckets is quarter and less empty*/
    ULONG wasted_space; /*how much memory is wasted in non full buckets*/
}HEAP_STAT_BUCKET_DETAILS;
#endif

/* Structure to pass parameters between functions for stats purpose
* structure is ordered so that it uses 8 bytes of mem
* client_id - client to be updated
* band_idx - band number to which given size belongs
* size - memory size that is allocated
* padding - number of bytes used extra by allocator to pad
* difference between reguested and really allocated block
*/
typedef struct heap_stat_params
{
    USHORT client_id;

#ifdef HEAP_STATS_EXTRA_DETAILED

    UBYTE band_idx;

#endif /*HEAP_STATS_EXTRA_DETAILED*/

    USHORT padding;
    size_t size;
}HEAP_STAT_PARAMS;


typedef struct dl_heap_context_stats
{
    UBYTE heap_tag; /*tag identifying heap for statistics output*/
    ULONG total_size;
    ULONG total_allocated;
    ULONG total_allocated_peak;
    HEAP_STAT_DETAILS stats_data[HEAP_STATS_MAX_CLIENT_NUMBER];
#ifdef HEAP_STATS_EXTRA_BUCKET_ANALYSIS
    HEAP_STAT_BUCKET_DETAILS stats_buckets[NUM_BUCKETS];
#endif
}DL_HEAP_CONTEXT_STATS;

extern void HeapStatsInit(DL_HEAP_CONTEXT_STATS *stat_ctx, size_t heap_size, UBYTE heap_tag, void (*pfn_statout)(void));
extern void HeapStatsZero(DL_HEAP_CONTEXT_STATS *stat_ctx);
extern void HeapCollectStatsMalloc(const HEAP_STAT_PARAMS *p_alloc_params, DL_HEAP_CONTEXT_STATS *stat_ctx);
extern void HeapCollectStatsFree(const HEAP_STAT_PARAMS *p_alloc_params, DL_HEAP_CONTEXT_STATS *stat_ctx);
extern void HeapCollectBucketStatsNewBucket(const USHORT bucket_id, DL_HEAP_CONTEXT_STATS *stat_ctx);
extern void HeapCollectBucketStatsDiscardBucket(const USHORT bucket_id, DL_HEAP_CONTEXT_STATS *stat_ctx);
extern STATUS HeapClientGetStatsEx (const USHORT client_id, HEAP_MEM_STATS *p_heap_stats, DL_HEAP_CONTEXT_STATS *stat_ctx);
extern STATUS HeapClientGetStats (const USHORT client_id, HEAP_MEM_STATS *p_heap_stats);
extern STATUS HeapGetStats (HEAP_MEM_STATS *p_heap_stats);
extern STATUS HeapGetStatsEx (HEAP_MEM_STATS *p_heap_stats, DL_HEAP_CONTEXT_STATS *stat_ctx);
extern size_t HeapGetLargestFreeBlock(void);
extern UBYTE HeapGetStatsBandIndex(size_t size);
extern void HeapCollectBucketStatsMalloc(ULONG bucket_mask,USHORT bucket_id, DL_HEAP_CONTEXT_STATS *stat_ctx);
extern void HeapCollectBucketStatsFree(ULONG bucket_mask, USHORT bucket_id, DL_HEAP_CONTEXT_STATS *stat_ctx);
extern void HeapOutputStatsEx(DL_HEAP_CONTEXT_STATS *stat_ctx);
extern void BucketOutputStatsEx(DL_HEAP_CONTEXT_STATS *stat_ctx);

#endif /*HEAP_INT_HEADER_INC*/

