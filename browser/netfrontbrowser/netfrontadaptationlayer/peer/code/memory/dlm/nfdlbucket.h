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
*  File Name           : dlbucket.h
*  Author              : Igor Kopriva
*  Originated          :
*
*  Description         : DL buckets specific header file. Definitions and headers specific to buckets only
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   koprivai  $$Date:   Nov 15 2007 18:20:14  $
*
******************************************************************************/
#ifndef DL_BUCKET_HEADER_INC
#define DL_BUCKET_HEADER_INC

struct mem_bucket {
#ifdef HEAP_EXTRA_SANITY
    ULONG sanity;
#endif
    struct mem_bucket *next;
    struct mem_bucket *prev;
    ULONG free; /*set bits mean free bucket items*/
#ifdef HEAP_EXTRA_DATA_INCLUDED
    USHORT client_ids[SLOTS_PER_BUCKET];
    USHORT item_size;
#ifdef HEAP_STATS_EXTRA_DETAILED
    UBYTE band_idx;
#endif /*HEAP_STATS_EXTRA_DETAILED*/
#endif /*HEAP_EXTRA_DATA_INCLUDED*/
};

extern void *DlHeapClientMallocBucket(USHORT client_id, size_t size, DL_HEAP_CONTEXT * ctx);
extern void DlHeapFreeBucket(void* ptr, DL_HEAP_CONTEXT * ctx);
extern size_t DlHeapMemsizeBucket(void* ptr, DL_HEAP_CONTEXT * ctx);
extern void *DlHeapClientReallocBucket(USHORT client_id, void *ptr, size_t newsize, DL_HEAP_CONTEXT * ctx);
extern void DlHeapStats(DL_HEAP_CONTEXT * ctx, size_t * free_mem, size_t * largest_block);


#endif
