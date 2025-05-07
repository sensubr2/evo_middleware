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
*  File Name           : MDiscard.c
*  Author              : LokeshB
*  Originated          :
*
*  Description         : Discarding Functionality within partition
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   lokeshb  $$Date:   Mar 22 2007 18:25:30  $
*
******************************************************************************/

#include <string.h>
#include "type.h"
#include "apitype.h"

#include "cmm_int.h"
#include "cmi_cmm.h"
#include "cmm_part.h"

/*******************************************************************************
 *
 *  Function Name : DiscardInPartition
 *  Description   : Called by Request fns. Discards appropriate blocks to satisfy 
 *					a higher priority request for block. 
 *					NOTE Log will still exist when associated block has been discarded
 *					although the log will not be in the linked list!
 *  Parameters    : in_p_tag (partition tag)
 *					request_size
 *					request_discard          
 *  Returns       : BOOLEAN result
 *    
 ******************************************************************************/
BOOLEAN DiscardInPartition(PARTITION_TAG *in_p_tag, size_t request_size, UBYTE request_discard)
{
	PARTITION_BLOCK *p_head;
	BOOLEAN target_found;
	BOOLEAN discard_successful = TRUE;
	BLOCK_LOG *search_tag;
	BLOCK_LOG *target;
	BLOCK_LOG *above_target;
	BLOCK_LOG *below_target;
	size_t discarded_memory;
	size_t suitable_memory;
	UBYTE target_discard;
	size_t target_size;
	unsigned int i;

	p_head = (PARTITION_BLOCK *) in_p_tag;
	
	/*If CMM_EVENTS_OUT_USED defined, output event debug string*/
#ifdef CMM_EVENTS_OUT_USED
	OutputEvent(DISCST, request_size, request_discard);
#endif

	/*Determine if there is enough memory to discard with discard level > request_discard*/

	/*Initialise*/
	suitable_memory = 0;

	/*Sum CMM_UNLOCKED memory with discard levels above request_discard*/
	for(i = (request_discard + 1) ; i <= MAX_DISCARD ; i++)
	{
		suitable_memory += p_head->discard_size[i];
	}

	/* IF not enough unlocked memory return FALSE*/
	if( suitable_memory < request_size )
	{	
		/*If CMM_EVENTS_OUT_USED defined, output event debug string*/
		#ifdef CMM_EVENTS_OUT_USED 
			OutputEvent(DISCENDER, request_size, request_discard);
		#endif
		return (FALSE);
	}

	/*Initialise*/
	discarded_memory=0;

	/*Loop until enough memory discarded*/
	while(discarded_memory < request_size )
	{
		/*Begin search from bottom of heap*/
		search_tag = p_head->last_used_link;
		target = p_head->last_used_link;
		target_size = 0;
		target_discard = request_discard;
		target_found = FALSE;

		/*Continue until reached top block in heap*/
		while( search_tag != p_head->first_link )
		{
			/*Determine whether suitable target*/
			if(GET_STATE(search_tag) == CMM_UNLOCKED)
			{	
				/*If lowest priority block seen so far, make target*/
				if(GET_DISCARD(search_tag) > target_discard)
				{
					target = search_tag;
					target_size = search_tag->size;
					target_discard = GET_DISCARD(search_tag);
					target_found = TRUE;
				}

				/*If same priority but largest block seen so far, make target*/
				else if((GET_DISCARD(search_tag) != NO_DISCARD) &&  (GET_DISCARD(search_tag) == target_discard)&&
						 (search_tag->size > target_size) )
				{
					target = search_tag;
					target_size = search_tag->size;
					target_discard = GET_DISCARD(search_tag);
					target_found = TRUE;
				}
			}
			/*Look at next block*/
			search_tag = TAG_ABOVE_IN_PARTITION(p_head, search_tag); 
		}
		
		/*If a target was succesfully found then discard this target*/
		if(target_found == TRUE)
		{

	/*Update stats before tag->size changes and set memory area to special value*/
	#ifdef _DEBUG
			StatCollectInPartition(in_p_tag, STAT_RELEASE, target);

			memset((void*)target->ptr, DISCARD_SET, target->size);
	#endif

			/*Remove target from linked list */
			above_target = TAG_ABOVE_IN_PARTITION(p_head, target);
			below_target = TAG_BELOW_IN_PARTITION(p_head, target);
			above_target->below = GET_OFFSET_IN_PARTITION(p_head, below_target);

			/*If target not last_link */
			if( below_target != p_head->end_of_list_ptr)
			{
				below_target->above = GET_OFFSET_IN_PARTITION(p_head, above_target);
			}

			/*If target is last_used_link then update last_used_link*/
			if( p_head->last_used_link == target )
			{
				p_head->last_used_link = above_target;
			}

			/*If target is also last_link, update last_link above_target's log*/
			if( p_head->last_link == target )
			{
				p_head->last_link = above_target;
				p_head->last_link->below = END_OF_LIST;
			}

			/*Update globals and locals*/
			discarded_memory += target_size;
			p_head->total_free_space += target_size;

			/*If target CMM_UNLOCKED, update discard_size array*/
			if(GET_STATE(target) == CMM_UNLOCKED)
			{
				p_head->discard_size[target_discard] -= target_size;
			}

			/*Update target log and give special linked list values which can be used as extra state verification*/
			target->size = 0;
			target->above = DISCARDED_OFFSET;
			target->below = DISCARDED_OFFSET;
			SET_STATE(target, CMM_DISCARDED);
		}
		else /*for some reason a target was not found even though discard_array indicated one should exist*/
		{
			discard_successful = FALSE;
			break;
		}
	}

	/*If CMM_EVENTS_OUT_USED defined, output event debug string*/
	#ifdef CMM_EVENTS_OUT_USED 
	if(discard_successful == TRUE)
	{
		OutputEvent(DISCENDOK, request_size, request_discard);
	}else
	{
		OutputEvent(DISCENDER, request_size, request_discard);	
	}
	#endif

	return (discard_successful);
}

