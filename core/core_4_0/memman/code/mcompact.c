/*****************************************************************************
*  Copyright (c) 1996  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core
*  Task/Module Name    : Compacting Memory Manager
*  File Name           : MCompact.c
*  Author              : LokeshB
*  Originated          :
*
*  Description         : Compaction Functionality within partition
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   lokeshb  $$Date:   Mar 22 2007 18:25:32  $
*
******************************************************************************/

#include <assert.h>
#include <string.h>
#include "type.h"
#include "ucos.h"

#ifdef ENABLE_LP64_SUPPORT
#include "stdint.h"
#endif /* ENABLE_LP64_SUPPORT */


#include "cmm_int.h"
#include "cmi_cmm.h"
#include "cmm_part.h"
#include "cmm_stat.h"

#ifdef GRAPHICS_CANVAS_DUMP
#include "canvasdump.h"
#endif

/*Local function prototypes*/
static BOOLEAN FindHoleInPartition(PARTITION_TAG *in_p_tag, BLOCK_LOG **p_down_list, size_t *p_hole_size, size_t request_size);
static BOOLEAN FindBlockForHoleInPartition(PARTITION_TAG *in_p_tag, BLOCK_LOG **p_up_list, BLOCK_LOG *down_list, size_t hole_size);
static BOOLEAN MoveBlockInPartition(PARTITION_TAG *in_p_tag, BLOCK_LOG *below_hole, BLOCK_LOG *source);
static BOOLEAN ShuffleBlockInPartition(PARTITION_TAG *in_p_tag, BLOCK_LOG *below_hole);



/*******************************************************************************
 *
 *  Function Name : BackgroundCompactInPartition
 *  Description   : Defragments memory blocks in user heap/partition.
 *
 *  Parameters    : in_p_tag
 *
 *  Returns       : none
 *
 ******************************************************************************/
void BackgroundCompactInPartition(PARTITION_TAG *in_p_tag)
{
    PARTITION_BLOCK *p_head;
    BLOCK_LOG *up_list;
    BLOCK_LOG *down_list;
    BOOLEAN found_hole;
    BOOLEAN found_block;
    size_t hole_size;
    UBYTE error;
    size_t unfrag_memory = 0;
    size_t working_limit = 0;
    BOOLEAN enable_compact = FALSE;
#ifdef GRAPHICS_CANVAS_DUMP
    BOOLEAN compaction_done = FALSE;
#endif

    MEM_DIAG_POST_BG_CMPT_PTN_TIME_START();

    p_head = (PARTITION_BLOCK *)in_p_tag;
    /* CQ870053:Sushi Bar navigation is not smooth under both categories and Subcategories after performing Wrap around */
    if(p_head->threshold == MIN_COMPACTION_THRESHOLD)
    {
        enable_compact = FALSE;
    }
    else if(p_head->threshold == MAX_COMPACTION_THRESHOLD)
    {
        enable_compact = TRUE;
    }
    else
    {
        /* Determine unfragmented memory size */
        unfrag_memory = GetUnfragSizeInPartition(in_p_tag);

        /* If degree of fragmentation is not within bounds perform background compaction*/
        working_limit = (p_head->total_free_space * (p_head->threshold)) / 100;
        if(unfrag_memory < working_limit)
        {
            enable_compact = TRUE;
        }
    }

    if(enable_compact)
    {
        /*If CMM_EVENTS_OUT_USED defined, output event debug string*/
#ifdef CMM_EVENTS_OUT_USED
        OutputEvent(COMPST, 0, 0);
#endif

        /*Start from beggining of linked list*/
        down_list = p_head->first_link;

        /*Loop until compacted all heap*/
        for(;;)
        {
            /*prevent change in globals and block logs while cycling linked list, moving blocks etc*/
            OSSemPend(p_head->p_CMM_event, 0, &error);

            /*If down_list has become an invalid tag*/
            if( (down_list == p_head->last_used_link)||
                (GET_STATE(down_list) == CMM_DISCARDED)||
                (GET_STATE(down_list) == CMM_NOT_USED)||
#ifdef ENABLE_LP64_SUPPORT
				((uintptr_t)down_list >= (uintptr_t)p_head->p_top_log) )
#else  
                ((unsigned int)down_list >= (unsigned int)p_head->p_top_log) )
#endif /* ENABLE_LP64_SUPPORT */

            {
                /*restart the process from the first link*/
                down_list = p_head->first_link;
            }

            /*Find a hole between blocks */
            found_hole = FindHoleInPartition(in_p_tag, &down_list, &hole_size, 0);

            /*If reached end of list then post semophore, break and return*/
            if (down_list == p_head->last_used_link)
            {
                OSSemPost(p_head->p_CMM_event);
                break;
            }
            /*If hole found*/
            else if(found_hole == TRUE)
            {
                /*Find block to fill hole */
                found_block = FindBlockForHoleInPartition(in_p_tag, &up_list, down_list, hole_size);

                /*If possible copy 'up_list' block to hole below 'down_list' block*/
                if( (found_block == TRUE)&&
                    (GET_STATE(up_list) == CMM_UNLOCKED)&&
                    (up_list != down_list) )
                {
#ifdef GRAPHICS_CANVAS_DUMP
                    compaction_done = TRUE;
#endif
                    /*move the block to new destination*/
                    MoveBlockInPartition(in_p_tag, down_list, up_list);

                    /* continue compaction process from newly copied block*/
                    down_list = TAG_ABOVE_IN_PARTITION(p_head, down_list);
                }
                else
                {
                    /*If possible, shuffle 'up_list' block into hole below 'down_list' block  */
                    if( GET_STATE(up_list) == CMM_UNLOCKED )
                    {
#ifdef GRAPHICS_CANVAS_DUMP
                        compaction_done = TRUE;
#endif
                        /*shuffle the block down in memory slightly*/
                        ShuffleBlockInPartition(in_p_tag, down_list);

                        /* continue compaction process from newly moved block*/
                        down_list = TAG_ABOVE_IN_PARTITION(p_head, down_list);
                    }
                }

                /*post semophore*/
                OSSemPost(p_head->p_CMM_event);
            }
        }
        /*If CMM_EVENTS_OUT_USED defined, output event debug string*/
#ifdef CMM_EVENTS_OUT_USED
        OutputEvent(COMPENDOK, request_size, 0);
#endif
#ifdef GRAPHICS_CANVAS_DUMP
        if (ENABLE_BACKGROUND_COMPACTION_DUMP && compaction_done)
        {
            CANVAS_DBG(("BCP BackgroundCompactInPartition with enable_compact TRUE"));
            CanvasDump_dumpAllCachedCanvas("BCP");
        }
#endif
    }

    MEM_DIAG_POST_BG_CMPT_PTN_TIME_END();
}


/*******************************************************************************
 *
 *  Function Name : CompactInPartition
 *  Description   : Defragments memory blocks in user heap.
 *  Parameters    : in_p_tag (partition tag)
 *                  request_size (memory needed)
 *                  *p_hole_start (tag by ref)
 *  Returns       : BOOLEAN (result) and
 *                  *p_hole_start (tag of block above suitable allocation position)
 *
 ******************************************************************************/
BOOLEAN CompactInPartition(PARTITION_TAG *in_p_tag, size_t request_size, BLOCK_LOG **p_hole_start)
{
    PARTITION_BLOCK *p_head;
    BLOCK_LOG *up_list;
    BLOCK_LOG *down_list;
    BOOLEAN found_hole;
    BOOLEAN found_block;
    size_t hole_size;
    size_t unfrag_memory;
#ifdef GRAPHICS_CANVAS_DUMP
    BOOLEAN compaction_done = FALSE;
#endif


    MEM_DIAG_POST_CMPT_PTN_TIME_START();

    p_head = (PARTITION_BLOCK *)in_p_tag;

    /*If CMM_EVENTS_OUT_USED defined, output event debug string*/
#ifdef CMM_EVENTS_OUT_USED
    OutputEvent(COMPST, request_size, 0);
#endif


    p_head->do_compaction = FALSE;

    /*Start from beggining of linked list*/
    down_list = p_head->first_link;

    /*Loop until either large enough hole found or until compacted all heap*/
    for(;;)
    {
        /*Determine unfrag_memory size*/
        unfrag_memory = GetUnfragSizeInPartition(in_p_tag);

        /*Find a hole between blocks*/
        found_hole = FindHoleInPartition(in_p_tag, &down_list, &hole_size, request_size);

        /*If reached end of list*/
        if(found_hole == FALSE)
        {
            /*If unfrag_memory large enough to satisfy request*/
            if(unfrag_memory >= (request_size + BLOCK_LOG_SIZE))
            {
                /*Return Tag associated with bottom block in heap*/
                *p_hole_start = p_head->last_used_link;

                /*If CMM_EVENTS_OUT_USED defined, output event debug string*/
#ifdef CMM_EVENTS_OUT_USED
                OutputEvent(COMPENDOK, request_size, 0);
#endif
#ifdef GRAPHICS_CANVAS_DUMP
                if (ENABLE_FOREGROUND_COMPACTION_DUMP && compaction_done)
                {
                    printf("FCP 1 CompactInPartition with do_compaction TRUE \n");
                    CanvasDump_dumpAllCachedCanvas("FCP");
                }
#endif
                return (TRUE);
            }

            /*If CMM_EVENTS_OUT_USED defined, output event debug string*/
#ifdef CMM_EVENTS_OUT_USED
            OutputEvent(COMPENDER, request_size, 0);
#endif

            if(p_head->do_compaction == FALSE)
            {
                /*A large enough hole to fit the request is not available. So try to create one*/
               p_head->do_compaction = TRUE;
               down_list = p_head->first_link;
               continue;
            }
            else
            {
#ifdef GRAPHICS_CANVAS_DUMP
                if (ENABLE_FOREGROUND_COMPACTION_DUMP && compaction_done)
                {
                    CANVAS_DBG(("FCP 2 CompactInPartition with do_compaction TRUE"));
                    CanvasDump_dumpAllCachedCanvas("FCP");
                }
#endif
               return (FALSE);
            }
        }

        /*Is hole large enough to satisfy memory request*/
        if ( (hole_size >= request_size)
             &&(unfrag_memory >= BLOCK_LOG_SIZE ) )
        {
            /*Return Tag of block above hole to Request fn*/
            *p_hole_start = TAG_ABOVE_IN_PARTITION(p_head, down_list);

            /*If CMM_EVENTS_OUT_USED defined, output event debug string*/
#ifdef CMM_EVENTS_OUT_USED
            OutputEvent(COMPENDOK, request_size, 0);
#endif
#ifdef GRAPHICS_CANVAS_DUMP
            if (ENABLE_FOREGROUND_COMPACTION_DUMP && compaction_done)
            {
                CANVAS_DBG(("FCP 3 CompactInPartition with do_compaction TRUE"));
                CanvasDump_dumpAllCachedCanvas("FCP");
            }
#endif
            return (TRUE);
        }

        /* If hole exists and compaction is needed then try to move or shuffle block */
        if((p_head->do_compaction == TRUE) && (down_list != p_head->last_used_link))
        {
#ifdef GRAPHICS_CANVAS_DUMP
            compaction_done = TRUE;
#endif

            /*Find block to fill hole */
            found_block = FindBlockForHoleInPartition(in_p_tag, &up_list, down_list, hole_size);

            /*If possible copy 'up_list' block to hole below 'down_list' block*/
            if( (found_block == TRUE)&&
                (GET_STATE(up_list) == CMM_UNLOCKED)&&
                (up_list != down_list) )
            {
                MoveBlockInPartition(in_p_tag, down_list, up_list) ;

                /* continue compaction process from newly copied block*/
                down_list = TAG_ABOVE_IN_PARTITION(p_head, down_list);
            }
            else
            {
                /*If possible, shuffle 'up_list' block into hole below 'down_list' block  */
                if( GET_STATE(up_list) == CMM_UNLOCKED )
                {
                    ShuffleBlockInPartition(in_p_tag, down_list);

                    /* continue compaction process from newly moved block*/
                    down_list = TAG_ABOVE_IN_PARTITION(p_head, down_list);
                }
            }
        }
    }

    MEM_DIAG_POST_CMPT_PTN_TIME_END();
}


/*******************************************************************************
 *
 *  Function Name : FindHoleInPartition
 *  Description   : Searches from top of heap down until it either finds a hole
 *                  or reaches the bottom block in the heap.
 *  Parameters    : in_p_tag (current partition tag)
 *                  p_down_list (presently investigated block)
 *                  *p_hole_size (var by ref)
 *  Returns       : BOOLEAN (rseult of search),*p_hole_size (size of any found hole)
 *
 ******************************************************************************/
static BOOLEAN FindHoleInPartition(PARTITION_TAG *in_p_tag, BLOCK_LOG **p_down_list, size_t *p_hole_size, size_t request_size)
{
    PARTITION_BLOCK *p_head;
    BLOCK_LOG *below_block;
    BOOLEAN found_hole;

    p_head = (PARTITION_BLOCK *) in_p_tag;

    /*Loop until find until a suitable hole is found or until reach of linked list*/
    for(;;)
    {
        /*Initialise *p_hole_size to zero*/
        *p_hole_size = 0;

        /*Loop until a hole is found or until reach end of linked list*/
        while( (*p_down_list != p_head->last_used_link) && (*p_hole_size == 0) )
        {
            /*Check for valid linked list*/
#ifdef _DEBUG
            if( (*p_down_list) != p_head->first_link )
            {
                CMMAssert( (TAG_BELOW_IN_PARTITION(p_head, TAG_ABOVE_IN_PARTITION(p_head, *p_down_list)) == (*p_down_list)),TAGER,1,1);
            }
            if( (*p_down_list)->below != END_OF_LIST)
            {
                CMMAssert( (TAG_ABOVE_IN_PARTITION(p_head, TAG_BELOW_IN_PARTITION(p_head, *p_down_list)) == (*p_down_list)),TAGER,1,2);
            }
#endif

            below_block = TAG_BELOW_IN_PARTITION(p_head, *p_down_list);
            *p_hole_size = (size_t)((*p_down_list)->ptr) - ( (size_t)(below_block->ptr) + below_block->size ) ;
            *p_down_list = below_block;
        }

        /*If compaction is not needed, only return if hole large enough to satisfy request*/
        if((*p_hole_size >= request_size)&&(p_head->do_compaction == FALSE))
        {
            /*Hole found*/
            found_hole = TRUE;

            break;
        }/*Else if hole exists and compaction is needed then return */
        else if((*p_hole_size != 0)&&(p_head->do_compaction == TRUE))
        {
            /*Hole found*/
            found_hole = TRUE;
            break;
        }
        /*Else if reached end of list*/
        if(*p_down_list == p_head->last_used_link)
        {
            /*Hole not found*/
            found_hole = FALSE;

            break;
        }

        }

    return (found_hole);
}

/*******************************************************************************
 *
 *  Function Name : FindBlockForHoleInPartition
 *  Description   : Searches through blocks in heap from the bottom up until
 *                  it either reaches the top or finds block to fill hole
 *  Parameters    : in_p_tag (current partition tag)
 *                  p_up_list (investigated block)
 *                  down_list ( block above hole),
 *                  hole_size ( size of hole to be filled)
 *  Returns       : p_up_list (tag of suitable block to fill hole)
 *
 ******************************************************************************/
static BOOLEAN FindBlockForHoleInPartition(PARTITION_TAG *in_p_tag, BLOCK_LOG **p_up_list, BLOCK_LOG *down_list, size_t hole_size)
{
    PARTITION_BLOCK *p_head;
    BLOCK_LOG *above_block;
    BOOLEAN found_block;

    p_head = (PARTITION_BLOCK *) in_p_tag;
    /*Start from bottom block in heap*/
    *p_up_list = p_head->last_used_link;

    /*Loop until block found to fill hole or reached end of linked list*/
    for(;;)
    {

        /*Check for valid linked list*/
#ifdef _DEBUG

        CMMAssert( (TAG_ABOVE_IN_PARTITION(p_head, *p_up_list) != *p_up_list),TAGER,6,3);
        CMMAssert( (TAG_BELOW_IN_PARTITION(p_head, *p_up_list) != *p_up_list),TAGER,6,3);

        if( (*p_up_list) != p_head->first_link )
        {
            CMMAssert( (TAG_BELOW_IN_PARTITION(p_head, TAG_ABOVE_IN_PARTITION(p_head, *p_up_list)) == (*p_up_list)),TAGER,1,3);
        }
        if( TAG_BELOW_IN_PARTITION(p_head, *p_up_list) != p_head->end_of_list_ptr)
        {
            CMMAssert( (TAG_ABOVE_IN_PARTITION(p_head, TAG_BELOW_IN_PARTITION(p_head, *p_up_list)) == (*p_up_list)),TAGER,1,4);
        }

#endif

        /* If block will fill hole and is unlocked*/
        if( ((*p_up_list)->size < hole_size)&&
            (GET_STATE(*p_up_list) == CMM_UNLOCKED))
        {
            found_block = TRUE;
            break;
        }

        /* If block is just above hole and is either:
         *  -too large for hole or
         *  -CMM_LOCKED                               */
        if(*p_up_list == down_list)
        {
            found_block = FALSE;
            break;
        }

        /*Continue search*/
        above_block = TAG_ABOVE_IN_PARTITION(p_head, *p_up_list);
        *p_up_list = above_block;

    }

    return (found_block);
}

/*******************************************************************************
 *
 *  Function Name : MoveBlockInPartition
 *  Description   : Moves block with tag ;'source' to the hole above the block
 *                  with tag ; 'below_hole'. If in background, different execution path!
 *  Parameters    : in_p_tag (current partition tag)
 *                  below_hole (tag of block below hole)
*                   source (tag of block to be moved to hole)
 *  Returns       : BOOLEAN result
 *
 ******************************************************************************/
static BOOLEAN MoveBlockInPartition(PARTITION_TAG *in_p_tag, BLOCK_LOG *below_hole, BLOCK_LOG *source)
{
    PARTITION_BLOCK *p_head;
    size_t source_size;
    UBYTE *copy_start;
    UBYTE *source_start;
    BLOCK_LOG *above_hole;
    BLOCK_LOG *above_source;
    BLOCK_LOG *below_source;

    MEM_DIAG_POST_MOVBLK_PTN_TIME_START();

    p_head = (PARTITION_BLOCK *) in_p_tag;

    /*Initialise local vars*/
    above_hole = TAG_ABOVE_IN_PARTITION(p_head, below_hole);
    above_source = TAG_ABOVE_IN_PARTITION(p_head, source);
    below_source = TAG_BELOW_IN_PARTITION(p_head, source);
    source_size = source->size;
    source_start = (UBYTE *)(source->ptr);

    /*Copy from source to hole*/
    copy_start = (UBYTE*)(above_hole->ptr) - source_size;

    p_head->override_memmove((void*)copy_start, (const void*)source_start, source_size);

    /*if DEBUG, set old source memory area to special value*/
#ifdef _DEBUG
    memset(source_start, COMPACT_SET, source_size);
#endif

    /*Make 'source' log now point to beginning of copied block*/
    source->ptr = copy_start;

    /*if 'source' is no longer going to be last used log, update last_used_link*/
    if( (source == p_head->last_used_link)&&(above_source != above_hole) )
    {
        p_head->last_used_link = above_source;
    }

    /*if 'source' is no longer going to be last log, update last_link*/
    if( (source == p_head->last_link)&&(above_source != above_hole) )
    {
        p_head->last_link = above_source;
        p_head->last_link->below = END_OF_LIST;
    }

    /*Remove 'source' from list*/
    above_source->below = GET_OFFSET_IN_PARTITION(p_head, below_source);
    if(below_source != p_head->end_of_list_ptr)
    {
        below_source->above = GET_OFFSET_IN_PARTITION(p_head, above_source);
    }

    /*Re-enter 'source' into new position in linked list*/
    source->above = GET_OFFSET_IN_PARTITION(p_head, above_hole);
    source->below = GET_OFFSET_IN_PARTITION(p_head, below_hole);
    above_hole->below = GET_OFFSET_IN_PARTITION(p_head, source);
    below_hole->above = GET_OFFSET_IN_PARTITION(p_head, source);

    MEM_DIAG_POST_MOVBLK_PTN_TIME_END();
    return (TRUE);
}


/*******************************************************************************
 *
 *  Function Name : ShuffleBlockInPartition
 *  Description   : Similar to 'MoveBlock' except called when ;
 *                  hole_size < source_size.
 *  Parameters    : in_p_tag (partition tag)
 *                  source (tag of block to be shuffled)
 *  Returns       : BOOLEAN result
 *
 ******************************************************************************/
static BOOLEAN ShuffleBlockInPartition(PARTITION_TAG *in_p_tag, BLOCK_LOG *source)
{
    PARTITION_BLOCK *p_head;
    size_t source_size;
    UBYTE *copy_start;
    UBYTE *source_start;
    UBYTE *source_end,*copy_end;
    BLOCK_LOG *above_hole;
#ifdef _DEBUG
    size_t memset_size;
#endif /* _DEBUG */

    MEM_DIAG_POST_SFLBLK_PTN_TIME_START();

    p_head = (PARTITION_BLOCK *)in_p_tag;

    /*Initialise local vars*/
    above_hole = TAG_ABOVE_IN_PARTITION(p_head, source);
    source_size = source->size;
    source_start = (UBYTE *)(source->ptr);
    source_end = source_start + source_size;
    copy_end = (UBYTE *)(above_hole->ptr);
    copy_start = copy_end - source_size;

    p_head->override_memmove((void*)copy_start, (const void*)source_start, source_size);

/*If DEBUG, set source to special value to indicate compaction occured here*/
#ifdef _DEBUG
    memset_size = (copy_end - source_end);
    memset(source_start,COMPACT_SET,memset_size);
#endif

    /*Update source log*/
    source->ptr = (UBYTE*)(above_hole->ptr) - source_size;

    MEM_DIAG_POST_SFLBLK_PTN_TIME_END();
    return (TRUE);
}


