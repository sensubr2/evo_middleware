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
*  File Name           : MRelease.c
*  Author              : LokeshB
*  Originated          :
*
*  Description         : Releases an allocated memory block within partition
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   lokeshb  $$Date:   Mar 22 2007 18:25:30  $
*
******************************************************************************/
/* ANSI includes */
#include <assert.h>
#include <string.h>

/* General includes */
#include "ucos.h"

/* HDI includes */
#include "type.h"

/* API includes */
#include "apitype.h"

/* Intra module includes */
#include "cmm_int.h"
#include "cmi_cmm.h"
#include "cmm_part.h"

/*******************************************************************************
 *
 *  Function Name : CMIMemoryReleaseInPartition
 *  Description   : Core :Frees the memory block and places the corresponding log
 *					( now CMM_NOT_USED) at the end of the linked list
 *  Parameters    : in_p_tag (partition tag)
 *					m_tag ( describing memory block)
 *  Returns       : STATUS result
 *
 ******************************************************************************/
STATUS CMIMemoryReleaseInPartition(PARTITION_TAG in_p_tag, MEMORY_TAG *m_tag)
{
	PARTITION_BLOCK *p_head;
	BLOCK_LOG *above_block;
	BLOCK_LOG *below_block;
	BLOCK_LOG *target;
	UBYTE error;

#ifdef _DEBUG
	USHORT i;
#endif
	BLOCK_LOG *tag;

	/*cast void* to BLOCK_LOG* */
	tag = (BLOCK_LOG*)(*m_tag);
	/*cast void* to PARTITION_BLOCK* */
	p_head = (PARTITION_BLOCK *)in_p_tag;

	/*Pend CMM semophore*/
	OSSemPend(p_head->p_CMM_event, 0, &error);
	assert(error == OS_NO_ERR);

/*****************************Debug Traps**************************************/
#ifdef _DEBUG
	/*Check for valid block state*/
	CMMAssert(( (GET_STATE(tag) == CMM_LOCKED)||
				(GET_STATE(tag) == CMM_UNLOCKED)||
				(GET_STATE(tag) == CMM_DISCARDED) ),TAGER,6,1);

	/*Check for valid linked list if block not discarded*/
	if( GET_STATE(tag) != CMM_DISCARDED )
	{

        CMMAssert( (TAG_ABOVE_IN_PARTITION(p_head, tag) != tag),TAGER,6,3);
        CMMAssert( (TAG_BELOW_IN_PARTITION(p_head, tag) != tag),TAGER,6,3);

		CMMAssert( (TAG_BELOW_IN_PARTITION(p_head, TAG_ABOVE_IN_PARTITION(p_head, tag)) == tag), TAGER,6,2 );
		if( tag->below != END_OF_LIST )
		{
			CMMAssert( (TAG_ABOVE_IN_PARTITION(p_head, TAG_BELOW_IN_PARTITION(p_head, tag)) == tag),TAGER,6,3);
		}

		/*Check for valid ownership if block not discarded*/
		/*CMMAssert( (GET_OWNER(tag) == OSGetTaskID()),OWNERER,6,1);*/

	}
	else /*Block must have been discarded, verify this*/
	{
		CMMAssert(	((tag->above == DISCARDED_OFFSET)&&
					(tag->below == DISCARDED_OFFSET)&&
					(tag->size == 0)), TAGER,6,4  );
	}

#endif
/*******************************************************************************/
	/*If block in discarded state then log will not be in linked list (special case)*/
	if(GET_STATE(tag) == CMM_DISCARDED )
	{
		/*make tag CMM_NOT_USED*/
		SET_STATE(tag, CMM_NOT_USED);

		/*Place tag at end of linked list*/
		p_head->last_link->below = GET_OFFSET_IN_PARTITION(p_head, tag);
		tag->above = GET_OFFSET_IN_PARTITION(p_head, p_head->last_link);
		tag->below = END_OF_LIST;
		p_head->last_link = tag;

		/*Set passed tag to NULL*/
		*m_tag = NULL;

		OSSemPost(p_head->p_CMM_event);

		return (OK);
	}

	/*Debug overflow detection*/
#ifdef _DEBUG

	/*check footer has not been overflowed into*/
	for(i = 0; i < FOOTER_SIZE; i++)
	{
		CMMAssert( (*( (UBYTE*)(tag->ptr) + i) == FOOTER_SET),OVFLER,6,1);
	}

	/*check header has not been overflowed into*/
	for(i=1; i<(HEADER_SIZE + 1); i++)
	{
		CMMAssert( (*( (UBYTE*)(tag->ptr) + tag->size - i) == HEADER_SET),UNFLER,6,1);
	}

	/*update stats*/
	StatCollectInPartition(in_p_tag, STAT_RELEASE, tag);

	/*Set contents to RELEASE_SET*/
	memset(tag->ptr, RELEASE_SET, tag->size);

#endif

	/*If log is the last used in linked list then no need to move it */
	if(tag == p_head->last_used_link)
	{
		/*tag's above block is now the last_used_link*/
		p_head->last_used_link = TAG_ABOVE_IN_PARTITION(p_head, p_head->last_used_link);
	}

	else
	{
		/*Remove log from present position in linked list*/
		above_block = TAG_ABOVE_IN_PARTITION(p_head, tag);
		below_block = TAG_BELOW_IN_PARTITION(p_head, tag);
		above_block->below = GET_OFFSET_IN_PARTITION(p_head, below_block);
		below_block->above = GET_OFFSET_IN_PARTITION(p_head, above_block);

		/*Place log at very end of linked list*/
		p_head->last_link->below = GET_OFFSET_IN_PARTITION(p_head, tag);
		tag->above = GET_OFFSET_IN_PARTITION(p_head, p_head->last_link);
		tag->below = END_OF_LIST;
		p_head->last_link = tag;
	}

	/*If block not CMM_UNLOCKED update discard_size array*/
	if( GET_STATE(tag) == CMM_UNLOCKED )
	{
		p_head->discard_size[ GET_DISCARD(tag) ] -= tag->size;
	}
	/*Set Log and globals*/
	p_head->total_free_space += tag->size;
	SET_STATE(tag, CMM_NOT_USED);

	/*Set passed tag to NULL*/
	*m_tag = NULL;

/*Destroy existence of unused top-logs (addition made 10/2/98)*/

	target = p_head->p_top_log - 1;

	/*Loop while no further CMM_NOT_USED top logs*/
	while(GET_STATE(target) == CMM_NOT_USED)
	{
		/*Remove unused top log target from linked list*/

		above_block = TAG_ABOVE_IN_PARTITION(p_head, target);
		below_block = TAG_BELOW_IN_PARTITION(p_head, target);

		/*set the unused log's content to a special value indicating it has been destroyed*/
		memset((void*)target, DESTROY_LOG_SET, BLOCK_LOG_SIZE);

		/* If target was last in linked list then update last_link*/
		if(target == p_head->last_link)
		{
			p_head->last_link = above_block;
			above_block->below = END_OF_LIST;
		}
		else
		/*If target was not last in linked list then update adjecent block logs*/
		{
			above_block->below = GET_OFFSET_IN_PARTITION(p_head, below_block);
			below_block->above = GET_OFFSET_IN_PARTITION(p_head, above_block);
		}

		/*Shrink top_log*/
		p_head->p_top_log -= 1;

		/*Update total_free_memory*/
		p_head->total_free_space += BLOCK_LOG_SIZE;

		/*Locate New target*/
		target = p_head->p_top_log - 1;
	}

	OSSemPost( p_head->p_CMM_event);

	return (OK);
}


