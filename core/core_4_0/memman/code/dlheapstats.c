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
*  Task/Module Name    : HEAP Memory Manager Statistics
*  File Name           : dlheapstats.c
*  Author              : Igor Kopriva
*  Originated          :
*
*  Description         :Records and outputs stats and significant events.
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   koprivai  $$Date:   Nov 15 2007 18:20:14  $
*
******************************************************************************/


/*File is compiled in non-production builds only*/

/* ANSI includes */
#include <stdlib.h>
#include <string.h>
#include <stdarg.h> /*required by apidebug.h*/

/* General includes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apixdbg.h"

/* Intermodule includes*/
#include "coredbg.h"
#include "dlheap.h"

/* Intramodule includes*/
#include "dlcommon.h"
#include "dlheapstats.h"
#include "dlapiheap.h"



/********** macros ************/

#ifdef HEAP_STATS_OUT

#define HEAP_STATS_PRINT_PERIOD (3U)  /*30seconds printouts*/
#endif

#define HEAP_STATS_MAX_BUFFER (256U)

#define FIRST_BUCKET (1u)
#define LAST_BUCKET (NUM_BUCKETS)
#define CORRECT_BUCKET_ID(id) (id - FIRST_BUCKET) /*bucket ID corrected by FIRST_BUCKET value for array indexing*/

#define BUCKET_FULL     (0xFFFFFFFFU)
#define BUCKET_EMPTY    (0x00000000U)

/********* variables ***********/

#ifdef HEAP_STATS_EXTRA_DETAILED

/*constant variable holding band thresholds for detailed stats*/
const ULONG c_heap_stat_band_list[HEAP_STATS_BAND_NUMBER] = HEAP_STATS_BAND_LIST;
#endif


/******* prototypes ********/

#ifdef HEAP_STATS_EXTRA_BUCKET_ANALYSIS
static UBYTE GetOnesNumber(ULONG bucket_mask);
#endif /*HEAP_STATS_EXTRA_BUCKET_ANALYSIS*/


/******* implementation ********/

/*******************************************************************************
 *
 *  Function Name : HeapStatsInit
 *  Description   : Inits all buffers and internal variables and registers print callback
 *  Parameters    : stats_ctx pointer to statistics context structures
 *                  heap_size - total size of the heap
 *                  heap_tag - tag to identify heap in statistics prints
 *                  pfn_statout - pointer to function to output statistics
 *  Returns       : none
 *
 ******************************************************************************/
void HeapStatsInit(DL_HEAP_CONTEXT_STATS *stat_ctx, size_t heap_size, UBYTE heap_tag, void (*pfn_statout)(void))
{
    if(stat_ctx != NULL)
    {

       HeapStatsZero(stat_ctx);
       stat_ctx->heap_tag = heap_tag;
       stat_ctx->total_size = heap_size;
#ifdef HEAP_STATS_OUT
        if(pfn_statout)
        {
          (void) DebugTask_PeriodicReg(pfn_statout, HEAP_STATS_PRINT_PERIOD);
        }
#endif
    }
}

/*******************************************************************************
 *
 *  Function Name : HeapStatsZero
 *  Description   : Zeroes all statistics + accepts stats context pointer
 *  Parameters    : stats_ctx pointer to statistics context structures
 *  Returns       : none
 *
 ******************************************************************************/
void HeapStatsZero(DL_HEAP_CONTEXT_STATS *stat_ctx)
{
    if(stat_ctx != NULL)
    {
        memset(stat_ctx->stats_data, 0, sizeof(HEAP_STAT_DETAILS) * HEAP_STATS_MAX_CLIENT_NUMBER);
        stat_ctx->total_allocated = 0ul;

#ifdef HEAP_STATS_EXTRA_BUCKET_ANALYSIS
        memset(stat_ctx->stats_buckets, 0, sizeof(HEAP_STAT_BUCKET_DETAILS) * NUM_BUCKETS);
#endif /*HEAP_STATS_EXTRA_BUCKET_ANALYSIS*/
    }
}


/*******************************************************************************
 *
 *  Function Name : HeapCollectStatsMalloc
 *  Description   : Updates stats for client and size passed in
 *  Parameters    : p_alloc_params - pointer to struct
 *                      with figures for updating stats
 *                  stats_ctx pointer to statistics context structures
 *  Returns       : none
 *
 ******************************************************************************/
void HeapCollectStatsMalloc(const HEAP_STAT_PARAMS *p_alloc_params, DL_HEAP_CONTEXT_STATS *stat_ctx)
{
    if(stat_ctx != NULL)
    {
        HEAP_STAT_DETAILS *p_heap_s_det = &(stat_ctx->stats_data[CLIENT_ID_USHORT_TO_UBYTE(p_alloc_params->client_id)]);

#ifdef HEAP_STATS_EXTRA_DETAILED

        HEAP_STAT_EXTRA_DETAILS *p_heap_s_ex_det = &(p_heap_s_det->band_stats[p_alloc_params->band_idx]);

#endif /*HEAP_STATS_EXTRA_DETAILED*/

        p_heap_s_det->Reqs++;
        p_heap_s_det->Mem += p_alloc_params->size;
        p_heap_s_det->Padding += p_alloc_params->padding;

        if (p_heap_s_det->MemPeak < p_heap_s_det->Mem)
        {
            p_heap_s_det->MemPeak = p_heap_s_det->Mem;
        }

        /*update largest blk allocated*/
        if(p_heap_s_det->MaxBlk < p_alloc_params->size)
        {
            p_heap_s_det->MaxBlk = p_alloc_params->size;
        }

        stat_ctx->total_allocated += p_alloc_params->size;

        if(stat_ctx->total_allocated_peak < stat_ctx->total_allocated)
        {
            stat_ctx->total_allocated_peak = stat_ctx->total_allocated;
        }

#ifdef HEAP_STATS_EXTRA_DETAILED

        p_heap_s_ex_det->Reqs++;
        p_heap_s_ex_det->Mem += p_alloc_params->size;
        p_heap_s_ex_det->Padding += p_alloc_params->padding;

        if (p_heap_s_ex_det->MemPeak < p_heap_s_ex_det->Mem)
        {
            p_heap_s_ex_det->MemPeak = p_heap_s_ex_det->Mem;
        }

#endif /*HEAP_STATS_EXTRA_DETAILED*/
    }
}


/*******************************************************************************
 *
 *  Function Name : HeapCollectStatsFree
 *  Description   : Updates stats for client and size passed in
 *  Parameters    : p_alloc_params - pointer to struct
 *                      with fugures for updating stats
 *                  stats_ctx pointer to statistics context structures
 *  Returns       : none
 *
 ******************************************************************************/
void HeapCollectStatsFree(const HEAP_STAT_PARAMS *p_alloc_params, DL_HEAP_CONTEXT_STATS *stat_ctx)
{
    if(stat_ctx != NULL)
    {
        HEAP_STAT_DETAILS *p_heap_s_det = &(stat_ctx->stats_data[CLIENT_ID_USHORT_TO_UBYTE(p_alloc_params->client_id)]);

#ifdef HEAP_STATS_EXTRA_DETAILED

                HEAP_STAT_EXTRA_DETAILS *p_heap_s_ex_det = &(p_heap_s_det->band_stats[p_alloc_params->band_idx]);

#endif /*HEAP_STATS_EXTRA_DETAILED*/

        /*basic sanity test*/
        if((p_heap_s_det->Mem < p_alloc_params->size)||(p_heap_s_det->Padding < p_alloc_params->padding))
        {
            HEAP_MGR_DBG((LOG_WARNING, __FILE__, __LINE__, "HeapCollectStatsFree", "HeapCollectStatsFree: Probably freeing unallocated memory"));
            ERR_HOLD_DEBUGGER();
        }

        p_heap_s_det->Rels++;
        p_heap_s_det->Mem -= p_alloc_params->size;
        p_heap_s_det->Padding-= p_alloc_params->padding;

        stat_ctx->total_allocated -= p_alloc_params->size; /*no need to test whether larger than size. covered by current if cond. */

#ifdef HEAP_STATS_EXTRA_DETAILED

            p_heap_s_ex_det->Rels++;
            p_heap_s_ex_det->Mem -= p_alloc_params->size;
            p_heap_s_ex_det->Padding -= p_alloc_params->padding;

#endif /*HEAP_STATS_EXTRA_DETAILED*/
    }
}


/*******************************************************************************
 *
 *  Function Name : HeapGetClientStatsEx - NOT REENTRANT
 *  Description   : Get stats for give client_id
 *  Parameters    : client_id - memory size that is allocated
 *                : p_heap_stats pointer to destination structure of stats
 *                  stats_ctx pointer to statistics context structures
 *
 *  Returns       : OK when all is right
 *                  NOT_OK when something failed. p_heap_stats content is invalid!
 *
 ******************************************************************************/
STATUS HeapClientGetStatsEx (const USHORT client_id, HEAP_MEM_STATS *p_heap_stats, DL_HEAP_CONTEXT_STATS *stat_ctx)
{
    const UBYTE ub_client_id = CLIENT_ID_USHORT_TO_UBYTE(client_id);
    STATUS retval = NOT_OK;

    /* Check pointer and correct client_id interface signature.
       Only API_IF client ids are supported so far.*/
    if((stat_ctx!=NULL)&&(p_heap_stats!=NULL)&&(CLIENT_ID_GET_IF(client_id)==API_IF))
    {
        p_heap_stats->num_mallocs = stat_ctx->stats_data[ub_client_id].Reqs;
        p_heap_stats->num_frees = stat_ctx->stats_data[ub_client_id].Rels;
        p_heap_stats->total_used = stat_ctx->stats_data[ub_client_id].Mem;
        p_heap_stats->largest_allocation = stat_ctx->stats_data[ub_client_id].MaxBlk;
        p_heap_stats->total_free = stat_ctx->total_size - stat_ctx->stats_data[ub_client_id].Mem;
        p_heap_stats->largest_free_block = HeapGetLargestFreeBlock();
        retval = OK;
    }

    return(retval);
}

/*******************************************************************************
 *
 *  Function Name : HeapGetStatsEx - NOT REENTRANT
 *  Description   : Get stats
 *  Parameters    : p_heap_stats pointer to destination structure of stats
 *                  stats_ctx pointer to statistics context structures
 *
 *  Returns       : OK when all is right
 *                  NOT_OK when something failed. p_heap_stats content is invalid!
 *
 ******************************************************************************/
STATUS HeapGetStatsEx (HEAP_MEM_STATS *p_heap_stats, DL_HEAP_CONTEXT_STATS *stat_ctx)
{
    USHORT client_id; /*must be USHORT*/
    STATUS retval = NOT_OK;

    if((p_heap_stats != NULL) && (stat_ctx != NULL))
    {
        (void)memset(p_heap_stats, 0, sizeof(HEAP_MEM_STATS));
        for(client_id=0U; client_id<HEAP_STATS_MAX_CLIENT_NUMBER; client_id++ )
        {
            if(stat_ctx->stats_data[client_id].Reqs) /*at least one memory operation done*/
            {
                p_heap_stats->num_mallocs += stat_ctx->stats_data[client_id].Reqs;
                p_heap_stats->num_frees += stat_ctx->stats_data[client_id].Rels;
                p_heap_stats->total_used += stat_ctx->stats_data[client_id].Mem;

                if (p_heap_stats->largest_allocation < stat_ctx->stats_data[client_id].MaxBlk)
                {
                    p_heap_stats->largest_allocation = stat_ctx->stats_data[client_id].MaxBlk;
                }
            }

            p_heap_stats->total_free = stat_ctx->total_size - stat_ctx->total_allocated;
        }

        p_heap_stats->largest_free_block = HeapGetLargestFreeBlock();

        retval = OK;
    }

    return(retval);
}

/*******************************************************************************
 *
 *  Function Name : HeapGetStatsBand - NOT REENTRANT
 *  Description   : Get the band for given size
 *  Parameters    : size - memory size that is allocated
 *
 *  Returns       : band index
 *
 ******************************************************************************/

#ifdef HEAP_STATS_EXTRA_DETAILED

UBYTE HeapGetStatsBandIndex(size_t size)
{
    static ULONG cached_size = 0UL;
    static UBYTE band_idx = 0U; /*when first size passed in is 0 then band is always 0*/
    UBYTE retval = HEAP_STATS_BAND_NUMBER; /*last band if not found*/

    /*a bit of caching*/
    if(size == cached_size)
    {
        retval = band_idx;
    }
    else
    {
        for(band_idx=0U; band_idx < HEAP_STATS_BAND_NUMBER; band_idx++)
        {
            if(c_heap_stat_band_list[band_idx] >= size)
            {
                retval = band_idx;
                break;
            }
        }

        cached_size = size;
        /*cache band_idx for last band as well*/
        band_idx = retval;
    }

    return retval;
}

#endif /*HEAP_STATS_EXTRA_DETAILED*/




#ifdef HEAP_STATS_OUT

/*******************************************************************************
 *
 *  Function Name : HeapOutputStatsEx
 *  Description   : Output stats into debug output. Should not be called from
 *                  other than debug task.
 *  Parameters    :
 *                  stats_ctx pointer to statistics context structures
 *
 *  Returns       :
 *
 ******************************************************************************/

void HeapOutputStatsEx(DL_HEAP_CONTEXT_STATS *stat_ctx)
{

    USHORT client_id; /*must be USHORT*/
    ULONG padding_sum = 0UL;

#ifdef HEAP_STATS_EXTRA_DETAILED

    UBYTE band_idx;
    HEAP_STAT_EXTRA_DETAILS *p_cl_band_stats;

#if HEAP_STATS_BAND_NUMBER>253U

    HEAP_MGR_DBG((LOG_WARNING, __FILE__, __LINE__, "HeapOutputStatsEx", "HEAP_STATS_BAND_NUMBER too big! Limit is 253."));

#endif /*HEAP_STATS_BAND_NUMBER>253U*/

    /*print headers*/
    HEAP_MGR_DBG((LOG_NOTICE, __FILE__, __LINE__, "HeapOutputStatsEx", "Heap identificator tag: %u", stat_ctx->heap_tag));


    /*print headers*/
    HEAP_MGR_DBG((LOG_NOTICE, __FILE__, __LINE__, "HeapOutputStatsEx", "client_id,   memory,  padding,   blocks, requests, releases, Mem Peak, Mem band"));

#else /*HEAP_STATS_EXTRA_DETAILED*/

    HEAP_MGR_DBG((LOG_NOTICE, __FILE__, __LINE__, "HeapOutputStatsEx", "client_id,   memory,  padding,   blocks, requests, releases, Mem Peak"));

#endif /*HEAP_STATS_EXTRA_DETAILED*/

    /*list all clients*/
    for(client_id=0U; client_id<HEAP_STATS_MAX_CLIENT_NUMBER; client_id++ )
    {
        if(stat_ctx->stats_data[client_id].Reqs) /*at least one memory operation done*/
        {
            HEAP_MGR_DBG((LOG_NOTICE, __FILE__, __LINE__, "HeapOutputStatsEx",
            "     0x%02hX,%9lu,%9lu,%9lu,%9lu,%9lu,%9lu",
                (UBYTE)client_id,
                stat_ctx->stats_data[client_id].Mem, /*memory*/
                stat_ctx->stats_data[client_id].Padding, /*padding bytes*/
                stat_ctx->stats_data[client_id].Reqs - stat_ctx->stats_data[client_id].Rels, /*owned blocks*/
                stat_ctx->stats_data[client_id].Reqs, /*mallocs made*/
                stat_ctx->stats_data[client_id].Rels, /*frees made*/
                stat_ctx->stats_data[client_id].MemPeak)); /*largest memory ever owned*/

            padding_sum += stat_ctx->stats_data[client_id].Padding;

#ifdef HEAP_STATS_EXTRA_DETAILED

            p_cl_band_stats = stat_ctx->stats_data[client_id].band_stats;
            for(band_idx=0U; band_idx < HEAP_STATS_BAND_NUMBER; band_idx++)
            {
                if(p_cl_band_stats[band_idx].Reqs) /*at least one memory operation done*/
                {
                    HEAP_MGR_DBG((LOG_NOTICE, __FILE__, __LINE__, "HeapOutputStatsEx",
                        "   ##0x%02hX,%9lu,%9lu,%9lu,%9lu,%9lu,%9lu,%9lu",
                        (UBYTE)client_id,
                        p_cl_band_stats[band_idx].Mem, /*memory*/
                        p_cl_band_stats[band_idx].Padding, /*padding bytes*/
                        p_cl_band_stats[band_idx].Reqs - p_cl_band_stats[band_idx].Rels, /*owned blocks*/
                        p_cl_band_stats[band_idx].Reqs, /*mallocs made*/
                        p_cl_band_stats[band_idx].Rels, /*frees made*/
                        p_cl_band_stats[band_idx].MemPeak, /*largest memory ever owned*/
                        c_heap_stat_band_list[band_idx]));
                }
            }

            /*last band*/
            if(p_cl_band_stats[HEAP_STATS_BAND_NUMBER].Reqs) /*at least one memory operation done*/
            {
                HEAP_MGR_DBG((LOG_NOTICE, __FILE__, __LINE__, "HeapOutputStatsEx",
                    "   ##0x%02hX,%9lu,%9lu,%9lu,%9lu,%9lu,%9lu, xxxxxxxx",
                    (UBYTE)client_id,
                    p_cl_band_stats[HEAP_STATS_BAND_NUMBER].Mem, /*memory*/
                    p_cl_band_stats[HEAP_STATS_BAND_NUMBER].Padding, /*paddig bytes*/
                    p_cl_band_stats[HEAP_STATS_BAND_NUMBER].Reqs - p_cl_band_stats[band_idx].Rels, /*owned blocks*/
                    p_cl_band_stats[HEAP_STATS_BAND_NUMBER].Reqs, /*mallocs made*/
                    p_cl_band_stats[HEAP_STATS_BAND_NUMBER].Rels, /*frees made*/
                    p_cl_band_stats[HEAP_STATS_BAND_NUMBER].MemPeak)); /*largest memory ever owned*/
            }

#endif /*HEAP_STATS_EXTRA_DETAILED*/

        }
    }

    HEAP_MGR_DBG((LOG_NOTICE, __FILE__, __LINE__, "HeapOutputStatsEx", "Total allocated:%lu, total allocated peak:%lu free:%lu, padding:%lu. ",stat_ctx->total_allocated, stat_ctx->total_allocated_peak, stat_ctx->total_size - stat_ctx->total_allocated, padding_sum));
}


#endif /*HEAP_STATS_OUT*/


#ifdef HEAP_STATS_EXTRA_BUCKET_ANALYSIS
/*******************************************************************************
 *
 *  Function Name : HeapCollectBucketStatsNewBucket
 *  Description   : Updates stats for given bucket(to be called after new bucket pre-alloc)
 *  Parameters    : bucket_id - synonym for bucket size ( item_size=bucket_id * sizeof(ULONG) )
 *                  stats_ctx pointer to statistics context structures
 *  Returns       : none
 *
 ******************************************************************************/
void HeapCollectBucketStatsNewBucket(const USHORT bucket_id, DL_HEAP_CONTEXT_STATS *stat_ctx)
{
    stat_ctx->stats_buckets[bucket_id].num_total++;
}

/*******************************************************************************
 *
 *  Function Name : HeapCollectBucketStatsDiscardBucket
 *  Description   : Updates stats for given bucket(to be called after bucket has been discarded)
 *  Parameters    : bucket_id - synonym for bucket size ( item_size=bucket_id * sizeof(ULONG) )
 *                  stats_ctx pointer to statistics context structures
 *  Returns       : none
 *
 ******************************************************************************/
void HeapCollectBucketStatsDiscardBucket(const USHORT bucket_id, DL_HEAP_CONTEXT_STATS *stat_ctx)
{
    stat_ctx->stats_buckets[bucket_id].num_total--;
}

/*******************************************************************************
 *
 *  Function Name : HeapCollectBucketStatsMalloc
 *  Description   : Updates stats for given bucket(to be called after allocation)
 *  Parameters    : bucket_mask - mask where each bit means occupied position
 *                  bucket_id - synonym for bucket size ( item_size=bucket_id * sizeof(ULONG) )
 *                  stats_ctx pointer to statistics context structures
 *  Returns       : none
 *
 ******************************************************************************/
void HeapCollectBucketStatsMalloc(ULONG bucket_mask,USHORT bucket_id, DL_HEAP_CONTEXT_STATS *stat_ctx)
{
    UBYTE bucket_occupancy = GetOnesNumber(bucket_mask);
    ULONG bucket_size = ((ULONG) bucket_id + 1U) * sizeof(ULONG);
    HEAP_STAT_BUCKET_DETAILS *p_current_bucket = &stat_ctx->stats_buckets[bucket_id];

    p_current_bucket->num_total_alloc++;

    switch(bucket_occupancy)
    {
        case  1u: /*new bucket allocated*/
            p_current_bucket->wasted_space += bucket_size * (SLOTS_PER_BUCKET - 1u);
            p_current_bucket->num_quarter++;
            break;

        case  SLOTS_PER_BUCKET/4u +1u: /*crossed quarter border*/
            p_current_bucket->wasted_space -= bucket_size;
            p_current_bucket->num_quarter--;
            p_current_bucket->num_half++;
            break;

        case SLOTS_PER_BUCKET/2u +1u: /*crossed halve border*/
            p_current_bucket->wasted_space -= bucket_size;
            p_current_bucket->num_half--;
            break;

        default:
            p_current_bucket->wasted_space -= bucket_size;
            break;
    }

}

/*******************************************************************************
 *
 *  Function Name : HeapCollectBucketStatsFree
 *  Description   : Updates stats for given bucket(to be called after de-allocation)
 *  Parameters    : bucket_mask - mask where each bit means occupied position
 *                  bucket_id - synonym for bucket size ( item_size=bucket_id * sizeof(ULONG) )
 *                  stats_ctx pointer to statistics context structures
 *  Returns       : none
 *
 ******************************************************************************/
void HeapCollectBucketStatsFree(ULONG bucket_mask, USHORT bucket_id, DL_HEAP_CONTEXT_STATS *stat_ctx)
{
    UBYTE bucket_occupancy = GetOnesNumber(bucket_mask);
    ULONG bucket_size = ((ULONG) bucket_id + 1U) * sizeof(ULONG);
    HEAP_STAT_BUCKET_DETAILS *p_current_bucket = &stat_ctx->stats_buckets[bucket_id];

    p_current_bucket->num_total_alloc--;

    switch(bucket_occupancy)
    {
        case  0U: /*bucket deleted*/
            p_current_bucket->wasted_space -= bucket_size * (SLOTS_PER_BUCKET - 1u);
            p_current_bucket->num_quarter--;
            break;

        case  SLOTS_PER_BUCKET/4u: /*crossed quarter border*/
            p_current_bucket->wasted_space += bucket_size;
            p_current_bucket->num_quarter++;
            p_current_bucket->num_half--;
            break;

        case SLOTS_PER_BUCKET/2u: /*crossed halve border*/
            p_current_bucket->wasted_space += bucket_size;
            p_current_bucket->num_half++;
            break;

        default:
            p_current_bucket->wasted_space += bucket_size;
            break;
    }
}

#ifdef HEAP_STATS_OUT

/*******************************************************************************
 *
 *  Function Name : BucketOutputStats
 *  Description   : outputs stats onto debug trace
 *  Parameters    :
 *                  stats_ctx pointer to statistics context structures
 *  Returns       :
 *
 ******************************************************************************/
void BucketOutputStatsEx( DL_HEAP_CONTEXT_STATS *stat_ctx )
{
    static char str_buf[HEAP_STATS_MAX_BUFFER] = "";
    static char tmp_buf[32];
    UBYTE i;
    USHORT str_buf_len = HEAP_STATS_MAX_BUFFER;
    ULONG wasted_total = 0UL;
    ULONG half_total = 0UL;
    ULONG quarter_total = 0UL;
    ULONG total_buckets = 0UL;

    /*print headers*/
    HEAP_MGR_DBG((LOG_NOTICE, __FILE__, __LINE__, "BucketOutputStatsEx", "Heap identificator tag: %u", stat_ctx->heap_tag));

    str_buf[0] = 0;
    str_buf_len = HEAP_STATS_MAX_BUFFER;
    /*print headers*/
    for(i=FIRST_BUCKET; i<=LAST_BUCKET; i++)
    {
        (void)nds_snprintf(tmp_buf, 32U, ",%7lu", i * sizeof(ULONG) );
        strncat(str_buf, tmp_buf, str_buf_len);
        str_buf_len -= (USHORT)nds_strnlen(tmp_buf, 32U);
    }

    HEAP_MGR_DBG((LOG_NOTICE, __FILE__, __LINE__, "BucketOutputStatsEx", "bucket sizes %s", str_buf));

    str_buf[0] = 0;
    str_buf_len = HEAP_STATS_MAX_BUFFER;
    /*print headers*/
    for(i=FIRST_BUCKET; i<=LAST_BUCKET; i++)
    {
        (void)nds_snprintf(tmp_buf, 32U, ",%7lu", stat_ctx->stats_buckets[CORRECT_BUCKET_ID(i)].num_total_alloc );
        strncat(str_buf, tmp_buf, str_buf_len);
        str_buf_len -= (USHORT)nds_strnlen(tmp_buf, 32U);
    }

    HEAP_MGR_DBG((LOG_NOTICE, __FILE__, __LINE__, "BucketOutputStatsEx", "total allocs %s", str_buf));


    str_buf[0] = 0;
    str_buf_len = HEAP_STATS_MAX_BUFFER;
    /*print headers*/
    for(i=FIRST_BUCKET; i<=LAST_BUCKET; i++)
    {
        (void)nds_snprintf(tmp_buf, 32U, ",%7lu", stat_ctx->stats_buckets[CORRECT_BUCKET_ID(i)].num_total );
        total_buckets += stat_ctx->stats_buckets[CORRECT_BUCKET_ID(i)].num_total;
        strncat(str_buf, tmp_buf, str_buf_len);
        str_buf_len -= (USHORT)nds_strnlen(tmp_buf, 32U);
    }

    HEAP_MGR_DBG((LOG_NOTICE, __FILE__, __LINE__, "BucketOutputStatsEx", "      buckets%s", str_buf));

    str_buf[0] = 0;
    str_buf_len = HEAP_STATS_MAX_BUFFER;
    for(i=FIRST_BUCKET; i<=LAST_BUCKET; i++)
    {
        (void)nds_snprintf(tmp_buf, 32U, ",%7lu", stat_ctx->stats_buckets[CORRECT_BUCKET_ID(i)].num_half );
        half_total += stat_ctx->stats_buckets[CORRECT_BUCKET_ID(i)].num_half;
        strncat(str_buf, tmp_buf, str_buf_len);
        str_buf_len -= (USHORT)nds_strnlen(tmp_buf, 32U);
    }

    HEAP_MGR_DBG((LOG_NOTICE, __FILE__, __LINE__, "BucketOutputStatsEx", "half-full buc%s", str_buf));

    str_buf[0] = 0;
    str_buf_len = HEAP_STATS_MAX_BUFFER;
    for(i=FIRST_BUCKET; i<=LAST_BUCKET; i++)
    {
        (void)nds_snprintf(tmp_buf, 32U, ",%7lu", stat_ctx->stats_buckets[CORRECT_BUCKET_ID(i)].num_quarter );
        quarter_total += stat_ctx->stats_buckets[CORRECT_BUCKET_ID(i)].num_quarter;
        strncat(str_buf, tmp_buf, str_buf_len);
        str_buf_len -= (USHORT)nds_strnlen(tmp_buf, 32U);
    }

    HEAP_MGR_DBG((LOG_NOTICE, __FILE__, __LINE__, "BucketOutputStatsEx", "quarter f.buc%s", str_buf));

    str_buf[0] = 0;
    str_buf_len = HEAP_STATS_MAX_BUFFER;
    for(i=FIRST_BUCKET; i<=LAST_BUCKET; i++)
    {
        (void)nds_snprintf(tmp_buf, 32U, ",%7lu", stat_ctx->stats_buckets[CORRECT_BUCKET_ID(i)].wasted_space );
        wasted_total += stat_ctx->stats_buckets[CORRECT_BUCKET_ID(i)].wasted_space;
        strncat(str_buf, tmp_buf, str_buf_len);
        str_buf_len -= (USHORT)nds_strnlen(tmp_buf, 32U);
    }

    HEAP_MGR_DBG((LOG_NOTICE, __FILE__, __LINE__, "BucketOutputStatsEx", "wasted  space%s", str_buf));

    HEAP_MGR_DBG((LOG_NOTICE, __FILE__, __LINE__, "BucketOutputStatsEx", "total buckets: %lu,total half full: %lu,total quarter full: %lu,total wasted mem: %lu,",
                    total_buckets,
                    half_total,
                    quarter_total,
                    wasted_total));

}
#endif /*HEAP_STATS_OUT*/

/*******************************************************************************
 *
 *  Function Name : GetOnesNumber
 *  Description   : calculates how many items are in bucket
 *  Parameters    : bucket_mask - mask where each bit means occupied position
 *  Returns       : number of ones in bitfield
 *
 ******************************************************************************/
static UBYTE GetOnesNumber(ULONG bucket_mask)
{
    const UBYTE bitmask = 0x01U;
    UBYTE ret = ((UBYTE)bucket_mask) & bitmask;
    UBYTE i;

    /*optimization*/
    switch(bucket_mask & BUCKET_FREE_MASK)
    {
        /*usually freshly deleted bucket*/
        case BUCKET_EMPTY:
            ret = 0U;
            break;
        /*usually freshly allocated bucket*/
        case 0x00000001U:
            ret = 1U;
            break;

        /*full bucket*/
        case (BUCKET_FULL & BUCKET_FREE_MASK):
            ret = 0U;
            break;

        default:
        for(i=1U; i< SLOTS_PER_BUCKET; i++)
        {
            bucket_mask >>= 1;
            ret += ((UBYTE)bucket_mask) & bitmask;
        }
    }
    return ret;
}
#endif /*HEAP_STATS_EXTRA_BUCKET_ANALYSIS*/


