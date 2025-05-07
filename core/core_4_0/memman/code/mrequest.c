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
*  File Name           : MRequest.c
*  Author              : LokeshB
*  Originated          :
*
*  Description         : Requests for a memory block within partition.
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   lokeshb  $$Date:   Mar 22 2007 18:25:30  $
*
******************************************************************************/

#include <assert.h>
#include <string.h>
#include <stdio.h>

#include "type.h"
#include "apitype.h"
#include "ucos.h"

#include "cmm_int.h"
#include "cmi_cmm.h"
#include "cmm_part.h"

/*Local function prototypes*/
static void UseUnusedLogInPartition(PARTITION_TAG *in_p_tag, BLOCK_LOG *position, BLOCK_LOG **p_tag);
static void NewLogInPartition(PARTITION_TAG *in_p_tag, BLOCK_LOG *position, BLOCK_LOG **p_tag);
static void SetLogInPartition(PARTITION_TAG *in_p_tag, BLOCK_LOG **p_tag, UBYTE* p_point, size_t request_size, UBYTE request_discard);
static void InsertLogInPartition(PARTITION_TAG *in_p_tag, BLOCK_LOG *position, BLOCK_LOG **p_tag);
static size_t GetLeastCommonMultiple(size_t num1, size_t num2);

/******************************************************************************
 *	Function Name	: CMIMemoryRequestInPartition
 *
 *	Description		: Requests memory block within a partition.
 *
 *	Arguments		: p_tag (partition tag)
 *					  m_tag (memory tag)
 *					  request_discard,
 *					  request_size
 *
 *	Output			: m_tag contains the allocated memory block address.
 *
 ******************************************************************************/

/******************************************************************************
 *	How to use	: CMIMemoryRequestInPartition(p_tag,
 *											  &m_tag,
 *											  request_discard,
 *											  request_size);
 *	p_tag is the input - which was obtained from CMIPartitionRequest(...) API
 *	m_tag should be initialized to NULL, and is the output for the
 *	allocated memory block address
 ******************************************************************************/
STATUS CMIMemoryRequestInPartition(PARTITION_TAG in_p_tag,
                                            MEMORY_TAG *m_tag,
                                            UBYTE request_discard,
                                            size_t request_size)
{
    BLOCK_LOG *position;
    PARTITION_BLOCK *p_head;
    STATUS result;
    size_t unfrag_memory;
    size_t working_limit;
    UBYTE *p_point;
    UBYTE error;

#ifdef _DEBUG
    UBYTE *ptr_struct;
#endif

    BOOLEAN comp_success;
    BOOLEAN disc_success;
    BLOCK_LOG **p_tag;
    size_t requiredAlignment = WORD_MODULUS;

    /* typecase p_tag and in_p_tag */
    p_tag = (BLOCK_LOG **) m_tag;
    p_head = (PARTITION_BLOCK *) in_p_tag;


/*****************************Debug traps**************************************/
#ifdef _DEBUG

    /*Check for valid discard request*/
    CMMAssert((request_discard <= MAX_DISCARD), DISCRER, request_size, request_discard);

    /* If debug, request more memory for header and footer overflow detection */
    request_size += HEADER_SIZE;
    request_size += FOOTER_SIZE;

#endif /*(_DEBUG)*/
/****************************************************************************/

    /* Pend CMM semophore */
    OSSemPend(p_head->p_CMM_event, 0, &error);
    assert(error == OS_NO_ERR);
    /********************** Aligning given size to be multiple of baseAlignment --start-- *************/
    if(p_head->baseAlignment )
    {
        requiredAlignment = GetLeastCommonMultiple(p_head->baseAlignment , WORD_MODULUS);
    }
    if( (request_size % requiredAlignment) != 0 )
    {
        request_size += (requiredAlignment - (request_size % requiredAlignment));
    }
    /********************** Aligning given size to be multiple of baseAlignment -- end--*************/


    /* Determine unfragmented memory size */
    unfrag_memory = GetUnfragSizeInPartition(in_p_tag);

    /* If unfrag_memory is large enough and degree of fragmentation within bounds */
    /* Use integer arithmetic only !!! */
    working_limit = (p_head->total_free_space * FRAGMENTATION_THRESHOLD) / 10;
    if( (unfrag_memory >= (request_size + BLOCK_LOG_SIZE) )&&
        (unfrag_memory > working_limit) )
    {
        /* Get Bottom Pointer */
        p_point = (p_head->last_used_link->ptr);

        /* Place request in unfrag memory (fast request route) */
        p_point -= request_size;
        InsertLogInPartition(in_p_tag, p_head->last_used_link, p_tag);
        SetLogInPartition(in_p_tag, p_tag, p_point, request_size, request_discard);
        result = OK;
    }
    else
    /* Compact and discard until request possible */
    {
        /* If total free memory is not large enough to satisfy request */
        if( p_head->total_free_space <= (request_size + BLOCK_LOG_SIZE) )
        {
            /* Start discarding */
            disc_success = DiscardInPartition(in_p_tag, request_size, request_discard);

            /* If couldn't even find enough memory of low enough priority to discard */
            if(disc_success == FALSE)
            {
                OSSemPost(p_head->p_CMM_event);

                /* Output event debug string */
                OutputEvent(REQER, request_size, request_discard);
                *p_tag = NULL;
                return (ERROR);
            }
        }

        /* Enough total free memory exists but this memory is fragmented,
         hence compact and discard until large enough hole found */
        do
        {
            /*Begin compacting*/
            comp_success = CompactInPartition(in_p_tag, request_size, &position);

            /*If compaction fails to find large enough hole*/
            if(comp_success == FALSE)
            {
                /*Start discarding*/
                disc_success = DiscardInPartition(in_p_tag, request_size, request_discard);

                /*If couldn't even find enough memory of low enough priority to discard*/
                if(disc_success == FALSE)
                {
                    OSSemPost(p_head->p_CMM_event);

                    /*Output event debug string if possible*/
                    OutputEvent(REQER, request_size, request_discard);
                    *p_tag = NULL;
                    return (ERROR);
                }
            }
        }
        while( comp_success == FALSE );

        /*Place request in found hole*/
        p_point = position->ptr;
        p_point -= request_size;
        InsertLogInPartition(in_p_tag, position, p_tag);
        SetLogInPartition(in_p_tag, p_tag, p_point, request_size, request_discard);
        result = OK;
    }


    /*If debug set header and footer and update stats*/
#ifdef _DEBUG

    /*Check log given is correct (if fail then internal CMM lists corrupt!!)*/
    CMMAssert( (TAG_BELOW_IN_PARTITION(p_head, TAG_ABOVE_IN_PARTITION(p_head, *p_tag)) == (*p_tag)),TAGER,7,1);
    if( (*p_tag)->below != END_OF_LIST )
    {
        CMMAssert( (TAG_ABOVE_IN_PARTITION(p_head, TAG_BELOW_IN_PARTITION(p_head, *p_tag)) == (*p_tag)),TAGER,7,2);
    }

    /*Get pointer to bottom of footer*/
    ptr_struct = (*p_tag)->ptr;

    /*Memoryset footer*/
    memset(ptr_struct, FOOTER_SET, FOOTER_SIZE);

    /*Initialise block contents*/
    memset((ptr_struct + FOOTER_SIZE), INIT_SET, (request_size - HEADER_SIZE - FOOTER_SIZE) );

    /*Memoryset header*/
    memset((ptr_struct + request_size - HEADER_SIZE), HEADER_SET, HEADER_SIZE);

    /*Update stats*/
    StatCollectInPartition(in_p_tag, STAT_REQUEST, *p_tag);

#endif
    OSSemPost(p_head->p_CMM_event);
    return result;
}



/*
* This function is to get a least common multiple of given 2
*   numbers
*/
static size_t GetLeastCommonMultiple(size_t num1, size_t num2)
{
    size_t lcm = 1;/*lcm = least common multiple*/
    size_t maxIteration = num1 * num2;

    lcm = (num1 > num2) ? num1 : num2;
    while (maxIteration) {
        if (lcm % num1 == 0 && lcm % num2 == 0) {
            break;
        }
        ++lcm;
        maxIteration--;
    }
    return lcm;
}

/*******************************************************************************
 *
 *  Function Name : InsertLogInPartition
 *  Description   : Creates a log indicating state, size, discard level,
 *					present position etc of requested memory block
 *
 *  Parameters    : in_p_tag (describing partition tag)
 *					p_tag (uninit tag )
 *					position (tag of block above insertion point)
 *  Returns       : None
 *
 ******************************************************************************/
void InsertLogInPartition(PARTITION_TAG *in_p_tag, BLOCK_LOG *position, BLOCK_LOG **p_tag)
{
	PARTITION_BLOCK *p_head;

	p_head = (PARTITION_BLOCK *) in_p_tag;

	/*If unused log exists, now use it */
	if(p_head->last_used_link != p_head->last_link)
	{
		UseUnusedLogInPartition(in_p_tag, position, p_tag);
	}
	else
	{
	/*Create new log (no unused logs exist)*/
		NewLogInPartition(in_p_tag, position, p_tag);
	}
}

/*******************************************************************************
 *
 *  Function Name :UseUnusedLogInPartition
 *  Description   :Re-Uses the log of a block which has been released.
 *
 *  Parameters    : in_p_tag (partition tag)
 *					p_tag (uninit tag )
 *					position (tag of block above insertion point)
 *  Returns       : None
 *
 ******************************************************************************/
void UseUnusedLogInPartition(PARTITION_TAG *in_p_tag, BLOCK_LOG *position, BLOCK_LOG **p_tag)
{
	PARTITION_BLOCK *p_head;
	BLOCK_LOG *below_position;
	BLOCK_LOG *above_unused;
	BLOCK_LOG *below_unused;

	p_head = (PARTITION_BLOCK *) in_p_tag;

	/* If insertion position is at end of linked list*/
	if( position == p_head->last_used_link )
	{
		/* Tag of unused log */
		*p_tag = TAG_BELOW_IN_PARTITION(p_head, p_head->last_used_link);

		/* The unused log is now last_used_link */
		p_head->last_used_link = *p_tag;
	}
	else
	/*Place in linked list at insertion point*/
	{
		/*Tag of log above unused log*/
		above_unused = p_head->last_used_link;

		/*Tag of unused log*/
		*p_tag = TAG_BELOW_IN_PARTITION(p_head, p_head->last_used_link);

		/*Tag of log below unused log (maybe NULL)*/
		below_unused = TAG_BELOW_IN_PARTITION(p_head, *p_tag);

		/*Remove unused log from linked list*/
		above_unused->below = GET_OFFSET_IN_PARTITION(p_head, below_unused);
		if( below_unused == p_head->end_of_list_ptr )
		{
			p_head->last_link = above_unused;
		}
		else
		{
			below_unused->above = GET_OFFSET_IN_PARTITION(p_head, above_unused);
		}

		/*Place unused log in new position*/
		below_position = TAG_BELOW_IN_PARTITION(p_head, position);
		(*p_tag)->above = GET_OFFSET_IN_PARTITION(p_head, position);
		(*p_tag)->below = GET_OFFSET_IN_PARTITION(p_head, below_position);
		position->below = GET_OFFSET_IN_PARTITION(p_head, (*p_tag));
		below_position->above = GET_OFFSET_IN_PARTITION(p_head, (*p_tag));
	}
}

/*******************************************************************************
 *
 *  Function Name : NewLogInPartition
 *  Description   : No unsed logs exist so new log will be created above the
 *					top log in the heap
 *  Parameters    : in_p_tag
 *					p_tag (uninit tag )
 *					position (tag of block above insertion point)
 *  Returns       : None
 *
 ******************************************************************************/
void  NewLogInPartition(PARTITION_TAG *in_p_tag, BLOCK_LOG *position, BLOCK_LOG **p_tag )
{
	BLOCK_LOG *below_position;
	PARTITION_BLOCK *p_head;

	p_head = (PARTITION_BLOCK *) in_p_tag;

	/*Create new log*/
	(*p_tag) = p_head->p_top_log;
	p_head->p_top_log += 1;
	p_head->total_free_space -= BLOCK_LOG_SIZE;

	/*If new position is at end of linked list*/
	if( position == p_head->last_used_link )
	{
		/*Previous last link points to this the new last link*/
		p_head->last_link->below = GET_OFFSET_IN_PARTITION(p_head, (*p_tag));

		/* This the new last link points to previous last link */
		(*p_tag)->above = GET_OFFSET_IN_PARTITION(p_head, p_head->last_link);

		/* No blocks below	*/
		(*p_tag)->below = END_OF_LIST;

		/* This log now last link*/
		p_head->last_link = (*p_tag);

		/* This log also now last_used_log*/
		p_head->last_used_link = (*p_tag);
	}
	else
	/*New log to be inserted below 'position' in linked list*/
	{
		/*Tag of log below insertion point*/
		below_position = TAG_BELOW_IN_PARTITION(p_head, position);

		/*get new log's pointers */
		(*p_tag)->above = GET_OFFSET_IN_PARTITION(p_head, position);

		/*Update logs above and below insertion point */
		(*p_tag)->below = GET_OFFSET_IN_PARTITION(p_head, below_position);
		position->below = GET_OFFSET_IN_PARTITION(p_head, (*p_tag));
		below_position->above = GET_OFFSET_IN_PARTITION(p_head, (*p_tag));
	}
}

/*******************************************************************************
 *
 *  Function Name : SetLogInPartition
 *  Description   : Sets contents of the Log and updates global variables
 *  Parameters    : in_p_tag (partition tag)
 *					p_tag ( tag of log to be set)
 *					p_point( pointer)
 *					request_size,
 *					UBYTE request_discard
 *  Returns       : None
 *
 ******************************************************************************/
void SetLogInPartition(PARTITION_TAG *in_p_tag, BLOCK_LOG **p_tag, UBYTE* p_point, size_t request_size, UBYTE request_discard)
{
	PARTITION_BLOCK *p_head;

	p_head = (PARTITION_BLOCK *) in_p_tag;
	/* Set log contents */
	SET_OWNER(*p_tag, OSGetTaskID());
	(*p_tag)->ptr = p_point;
	(*p_tag)->size = request_size;
	SET_STATE(*p_tag, CMM_UNLOCKED);
	SET_LOCK_COUNT(*p_tag, 0);
	SET_DISCARD(*p_tag, request_discard);

	/* Update globals */
	p_head->discard_size[request_discard] += request_size;
	p_head->total_free_space -= request_size;
}



