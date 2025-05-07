/*****************************************************************************
*  Copyright (c) 2020  : Synamedia, All rights reserved
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core
*  Task/Module Name    : Compacting Memory Manager
*  File Name           : PRequest.c
*  Author              : LokeshB
*  Originated          :
*
*  Description         : initializes the partition.
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   lokeshb  $$Date:   Mar 22 2007 18:25:30  $
*
******************************************************************************/

#include <stdio.h>
#include <string.h>
#include <assert.h>

#include "cmm_part.h"

#ifdef ENABLE_LP64_SUPPORT
#include "stdint.h"
#endif /* ENABLE_LP64_SUPPORT */

#include "cmm_stat.h"

#define CURRENTLY_NOT_SUPPORTED (0xFCFD)
#define CMM_SENTINAL_SIZE 8
extern STATUS CreateMutualExclusiveSemaphore(OS_EVENT **sem_info); /*Declared in sempool.c*/

extern PARTITION_TAG start_of_partition_list;	/* declared in cmm_task.c */
static UBYTE IsPowerOfTwo(size_t num);

/******************************************************************************
 *  Function Name   : CMIPartitionRequest
 *
 *  Description     : Initializes the partition table info.
 *                    All the global information that is pertaining to memory
 *                    blocks will exist in this partition control block.
 *                    In existing CMM this was maintained as global symbols.
 *
 *  Arguments       : p_tag - partition tag, output
 *                    size  - size of the partition
 *                    base_addr - base address of the partition array
 *
 *  Output          : p_tag will gets partition base address.
 *                    All operation which has to be performed on each partition
 *                    is through p_tag only.
 ******************************************************************************/
/*  How to use      : declare PARTITION_TAG p_tag = NULL; // single pointer
 *                      then call using
 *                      CMIPartitionRequest(&p_tag, size, base_addr);
 ******************************************************************************/

STATUS CMIPartitionRequest(PARTITION_TAG *p_tag,
                                    size_t size,
                                    void *base_addr)
{
    PARTITION_BLOCK *p_head;
    PARTITION_TAG *start_of_memory_block;
    BLOCK_LOG *sentinel;
    STATUS status = NOT_OK; /*Return the status*/

    if (base_addr == NULL)  /* partition to be allocated from existing CMM heap */
    {
        status = CURRENTLY_NOT_SUPPORTED;
    }
    else    /*  user partition created from the specified array */
    {
        p_head = (PARTITION_BLOCK *) base_addr;
        start_of_memory_block = (PARTITION_TAG *) (p_head + 1);     /*  The very next address after
                                                                        partition control block */

        p_head->total_free_space = size;                /* set the available size */
        p_head->p_heap_start = (UBYTE *) start_of_memory_block; /* set the base address */
        p_head->do_compaction = FALSE;      /* set the compaction variable to FALSE */
        p_head->override_memmove= &memmove;
        p_head->baseAlignment = 0;

        /* maintain heap start for word alignment */

#ifdef ENABLE_LP64_SUPPORT
        if((uintptr_t)p_head->p_heap_start % WORD_MODULUS != 0)
        {
            p_head->total_free_space -= (WORD_MODULUS - ((uintptr_t)p_head->p_heap_start % WORD_MODULUS));
            p_head->p_heap_start += (WORD_MODULUS - ((uintptr_t)p_head->p_heap_start % WORD_MODULUS));
        }
#else
        if((unsigned int)p_head->p_heap_start % WORD_MODULUS != 0)
        {
            p_head->total_free_space -= (WORD_MODULUS - ((unsigned int)p_head->p_heap_start % WORD_MODULUS));
            p_head->p_heap_start += (WORD_MODULUS - ((unsigned int)p_head->p_heap_start % WORD_MODULUS));
        }
#endif /* ENABLE_LP64_SUPPORT */
        /* maintain heap end for word alignment */
        p_head->p_heap_end = p_head->p_heap_start + p_head->total_free_space - PARTITION_BLOCK_SIZE;

#ifdef ENABLE_LP64_SUPPORT
        if((uintptr_t)p_head->p_heap_end % WORD_MODULUS != 0)
        {
            p_head->total_free_space -= ( (uintptr_t)p_head->p_heap_end % WORD_MODULUS );
            p_head->p_heap_end -= ((uintptr_t)p_head->p_heap_end % WORD_MODULUS);
        }
#else

        if((unsigned int)p_head->p_heap_end % WORD_MODULUS != 0)
        {
            p_head->total_free_space -= ( (unsigned int)p_head->p_heap_end % WORD_MODULUS );
            p_head->p_heap_end -= ((unsigned int)p_head->p_heap_end % WORD_MODULUS);
        }

#endif /* ENABLE_LP64_SUPPORT */

        /* initialize first memory block */
        p_head->p_top_log = (BLOCK_LOG *) p_head->p_heap_start;

        /* ptr indicating end of list */
        p_head->end_of_list_ptr = p_head->p_top_log - 1;

        /* set up linked lists */
        p_head->first_link = p_head->end_of_list_ptr;
        p_head->last_link = p_head->end_of_list_ptr;

        /* create sentinel */

        /* create new log */
        sentinel = p_head->p_top_log;
        p_head->p_top_log += 1;

        /* place in linked lists */
        sentinel->above = END_OF_LIST;
        sentinel->below = END_OF_LIST;
        p_head->last_link = sentinel;
        p_head->first_link = sentinel;
        p_head->last_used_link = sentinel;

        /* set contents of the block */
        SET_OWNER(sentinel, SENTINEL_ID);
        sentinel->ptr = p_head->p_heap_end - 8;
        sentinel->size = 8;
        SET_STATE(sentinel, CMM_LOCKED);
        SET_DISCARD(sentinel, NO_DISCARD);

        /*CQ 01264544: PARTITION_BLOCK_SIZE is allocated from the POOL to be created,
        all these sizes are WORD boundary aligned */
        p_head->total_free_space -= PARTITION_BLOCK_SIZE;
        p_head->total_free_space -= BLOCK_LOG_SIZE;
        p_head->total_free_space -= sentinel->size;
        strcpy(sentinel->ptr, "SNTNL");

        /* initialize discard_size array */
        memset(p_head->discard_size, 0, (MAX_DISCARD + 2) * sizeof(size_t));
        /*CQ 953924: [Stress]No output seen on TV and STB timer stuck in front panel  on continous entry/exit on iTV*/
        /* Create semaphore of depth 1 */
        status = CreateMutualExclusiveSemaphore(&p_head->p_CMM_event);

        /* CQ870053: */
        /*Setting the default value for threshold*/
        p_head->threshold = MAX_COMPACTION_THRESHOLD;

        /* maintain the partition list as they are created */
        if(NULL == start_of_partition_list)
        {
            start_of_partition_list = (PARTITION_TAG *)p_head;
            p_head->next_partition = NULL;
        }
        else
        {
            p_head->next_partition = (PARTITION_BLOCK *)start_of_partition_list;
            start_of_partition_list = (PARTITION_TAG *)p_head;
        }

        /* very important to update the p_tag pointer */
        *p_tag = p_head;
        MEM_DIAG_POST_USR_PTN_INFO(base_addr, size, p_head);

    }

    return (status);
}

static UBYTE IsPowerOfTwo(size_t num)
{
    UBYTE status = 0;

    if (num)
    {
        status = 1;
        while (num != 1)
        {
            if (num % 2 != 0)
            {
                status = 0;
                break;
            }
            num = num / 2;
        }
    }
    return status;
}
/******************************************************************************
 *  Function Name   :   CMIPartitionRequestWithBaseAlignment
 *
 *  Description     :   Initializes the partition table info.
 *                      All the global information that is pertaining to memory
 *                      blocks will exist in this partition control block.
 *                      In existing CMM this was maintained as global symbols.
 *                      Updates first_link address multiple of baseAlignment.
 *
 *  Arguments       :   p_tag   - partition tag, output
 *                      size    - size of the partition
 *                      base_addr - base address of the partition array
 *                      baseAlignment - The required base alignment for memory
 *                                      block in bytes, i.e, first link address
 *                                      are expected to be in multiples of "baseAlignment".
 *  Output          :   p_tag will gets partition base address.
 *                      All operation which has to be performed on each partition
 *                      is through p_tag only.
 ******************************************************************************/
/* How to use      :   declare PARTITION_TAG p_tag = NULL; // single pointer
 *                      then call using
 *                      CMIPartitionRequestWithBaseAlignment(&p_tag, size, base_addr, baseAlignment);
 ******************************************************************************/

STATUS CMIPartitionRequestWithBaseAlignment(PARTITION_TAG *p_tag,
                                    size_t size,
                                    void *base_addr,
                                    size_t baseAlignment)
{
    PARTITION_BLOCK *p_head;
    PARTITION_TAG *start_of_memory_block;
    BLOCK_LOG *sentinel;
    STATUS status = NOT_OK; /*Return the status*/
    size_t sentinelOffset = CMM_SENTINAL_SIZE;

    if ((base_addr == NULL) ||  /* partition to be allocated from existing CMM heap */
        (baseAlignment && IsPowerOfTwo(baseAlignment) == 0))/*baseAlignment should be power of 2*/
    {
        status = CURRENTLY_NOT_SUPPORTED;
    }
    else    /*  user partition created from the specified array */
    {
        p_head = (PARTITION_BLOCK *) base_addr;
        start_of_memory_block = (PARTITION_TAG *) (p_head + 1);     /*  The very next address after
                                                                        partition control block */

        p_head->total_free_space = size;                /* set the available size */
        p_head->p_heap_start = (UBYTE *) start_of_memory_block; /* set the base address */
        p_head->do_compaction = FALSE;      /* set the compaction variable to FALSE */
        p_head->override_memmove= &memmove;
        p_head->baseAlignment = baseAlignment;

        /* maintain heap start for word alignment */

#ifdef ENABLE_LP64_SUPPORT
        if((uintptr_t)p_head->p_heap_start % WORD_MODULUS != 0)
        {
            p_head->total_free_space -= (WORD_MODULUS - ((uintptr_t)p_head->p_heap_start % WORD_MODULUS));
            p_head->p_heap_start += (WORD_MODULUS - ((uintptr_t)p_head->p_heap_start % WORD_MODULUS));
        }
#else
        if((unsigned int)p_head->p_heap_start % WORD_MODULUS != 0)
        {
            p_head->total_free_space -= (WORD_MODULUS - ((unsigned int)p_head->p_heap_start % WORD_MODULUS));
            p_head->p_heap_start += (WORD_MODULUS - ((unsigned int)p_head->p_heap_start % WORD_MODULUS));
        }
#endif /* ENABLE_LP64_SUPPORT */
        /* maintain heap end for word alignment */
        p_head->p_heap_end = p_head->p_heap_start + p_head->total_free_space - PARTITION_BLOCK_SIZE;
#ifdef ENABLE_LP64_SUPPORT
        if((uintptr_t)p_head->p_heap_end % WORD_MODULUS != 0)
        {
            p_head->total_free_space -= ( (uintptr_t)p_head->p_heap_end % WORD_MODULUS );
            p_head->p_heap_end -= ((uintptr_t)p_head->p_heap_end % WORD_MODULUS);
        }
        if(baseAlignment > 1)
            sentinelOffset = ( (uintptr_t)p_head->p_heap_end % baseAlignment );
#else
        if((unsigned int)p_head->p_heap_end % WORD_MODULUS != 0)
        {
            p_head->total_free_space -= ( (unsigned int)p_head->p_heap_end % WORD_MODULUS );
            p_head->p_heap_end -= ((unsigned int)p_head->p_heap_end % WORD_MODULUS);
        }
        if(baseAlignment > 1)
            sentinelOffset = ((unsigned int)p_head->p_heap_end % baseAlignment);
#endif /* ENABLE_LP64_SUPPORT */
        /*sentinelOffset is the offset from p_heap_end and it has to follow 2 conditions.
            1. It is multiple of given base alignment +
            2. It has to accommodate partition sentinel with size CMM_SENTINAL_SIZE.
        */
        if (sentinelOffset < CMM_SENTINAL_SIZE)
        {/*if the sentinelOffset could not accommodate sentinel then adjust it to obey the 2 conditions*/
            if(baseAlignment < CMM_SENTINAL_SIZE)
            {
                sentinelOffset += (((CMM_SENTINAL_SIZE + baseAlignment) / baseAlignment) * baseAlignment);
            }
            else
            {
                sentinelOffset += baseAlignment;
            }
        }
        /* initialize first memory block */
        p_head->p_top_log = (BLOCK_LOG *) p_head->p_heap_start;

        /* ptr indicating end of list */
        p_head->end_of_list_ptr = p_head->p_top_log - 1;

        /* set up linked lists */
        p_head->first_link = p_head->end_of_list_ptr;
        p_head->last_link = p_head->end_of_list_ptr;

        /* create sentinel */

        /* create new log */
        sentinel = p_head->p_top_log;
        p_head->p_top_log += 1;

        /* place in linked lists */
        sentinel->above = END_OF_LIST;
        sentinel->below = END_OF_LIST;
        p_head->last_link = sentinel;
        p_head->first_link = sentinel;
        p_head->last_used_link = sentinel;

        /* set contents of the block */
        SET_OWNER(sentinel, SENTINEL_ID);
        sentinel->ptr = p_head->p_heap_end - sentinelOffset;
        sentinel->size = CMM_SENTINAL_SIZE;
        SET_STATE(sentinel, CMM_LOCKED);
        SET_DISCARD(sentinel, NO_DISCARD);

        /*CQ 01264544: PARTITION_BLOCK_SIZE is allocated from the POOL to be created,
        all these sizes are WORD boundary aligned */
        p_head->total_free_space -= PARTITION_BLOCK_SIZE;
        p_head->total_free_space -= BLOCK_LOG_SIZE;
        p_head->total_free_space -= sentinel->size;/*CMM_SENTINAL_SIZE*/
        strcpy(sentinel->ptr, "SNTNL");

        /* initialize discard_size array */
        memset(p_head->discard_size, 0, (MAX_DISCARD + 2) * sizeof(size_t));
        /*CQ 953924: [Stress]No output seen on TV and STB timer stuck in front panel  on continous entry/exit on iTV*/
        /* Create semaphore of depth 1 */
        status = CreateMutualExclusiveSemaphore(&p_head->p_CMM_event);

        /* CQ870053: */
        /*Setting the default value for threshold*/
        p_head->threshold = MAX_COMPACTION_THRESHOLD;

        /* maintain the partition list as they are created */
        if(NULL == start_of_partition_list)
        {
            start_of_partition_list = (PARTITION_TAG *)p_head;
            p_head->next_partition = NULL;
        }
        else
        {
            p_head->next_partition = (PARTITION_BLOCK *)start_of_partition_list;
            start_of_partition_list = (PARTITION_TAG *)p_head;
        }
        /* very important to update the p_tag pointer */
        *p_tag = p_head;
        MEM_DIAG_POST_USR_PTN_INFO(base_addr, size, p_head);
    }
    return (status);
}

/******************************************************************************
 *	Function Name	: CMIPartitionOverrideMemmove
 *
 *	Description		: Overrides memmove function used for 
 *					  Compaction with client move function
 *
 *	Arguments		: p_tag	- partition tag
 *					  override_memmove	- client move function
 ******************************************************************************/
void CMIPartitionOverrideMemmove (PARTITION_TAG p_tag, OVERRIDE_MEMMOVE override_memmove)
{
    PARTITION_BLOCK *p_head;
    p_head = (PARTITION_BLOCK *)p_tag;
    p_head->override_memmove = override_memmove;
}

/******************************************************************************
 *	Function Name	: GetUnfragSizeInPartition
 ******************************************************************************/
size_t GetUnfragSizeInPartition(PARTITION_TAG *p_tag)
{
	size_t unfrag_memory;
	PARTITION_BLOCK *p_head;

	p_head = (PARTITION_BLOCK *) p_tag;

	/*Check for tag and memory block collision. If fail, linked list or block log(s) corrupt.*/
#ifdef _DEBUG
	CMMAssert( ((BLOCK_LOG*)(p_head->last_used_link->ptr) >= p_head->p_top_log), TAGER, 2, 1) ;
#endif

	unfrag_memory = (size_t)(p_head->last_used_link->ptr) - (size_t)p_head->p_top_log;
	return (unfrag_memory);
}


