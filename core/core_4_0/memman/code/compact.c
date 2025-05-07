/*****************************************************************************
*  Copyright (c) 1998  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : 
*  Task/Module Name    : Compacting Memory Manager
*  File Name           : compact.c
*  Author              : Nick Howroyd
*  Originated          : 
*
*  Description         :Compaction Functionality.
*                      :See Tech Pubs 1134
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.11  $$Author:   vimaladhithank  $$Date:   Feb 16 2007 16:29:02  $
*
******************************************************************************/

#include <assert.h>
#include <string.h>
#include "type.h"
#include "ucos.h"
#include "cmm_int.h"
#include "cmi_cmm.h"

#include "cmm_stat.h"
#ifdef ENABLE_LP64_SUPPORT
#include "stdint.h"
#endif /* ENABLE_LP64_SUPPORT */

/*Local function prototypes*/
static BOOLEAN FindHole(BLOCK_LOG **p_down_list, size_t *p_hole_size, size_t request_size); 
static BOOLEAN FindBlockForHole(BLOCK_LOG **p_up_list, BLOCK_LOG *down_list, size_t hole_size);
static BOOLEAN MoveBlock(BLOCK_LOG *below_hole, BLOCK_LOG *source);
static BOOLEAN ShuffleBlock(BLOCK_LOG *below_hole);

/*Whether to perform compaction or not. 
If this is false, the compact function will only search for a hole to fill the request*/
static BOOLEAN perform_compaction = FALSE;


/*******************************************************************************
 *
 *  Function Name : BackgroundCompact
 *  Description   : Defragments memory blocks in heap. Called by cmm_task()
 *					
 *  Parameters    : none
 *					
 *  Changes       :	linked list 
 *  Returns       : none
 *    
 ******************************************************************************/
void BackgroundCompact(void)
{
	BLOCK_LOG *up_list;
	BLOCK_LOG *down_list;
	BOOLEAN found_hole;
	BOOLEAN found_block;
	size_t hole_size;
	UBYTE error;

	MEM_DIAG_POST_BG_CMPT_TIME_START();

	/*If CMM_EVENTS_OUT_USED defined, output event debug string*/
#ifdef CMM_EVENTS_OUT_USED 
	OutputEvent(COMPST, 0, 0);
#endif
	
	/*Start from beggining of linked list*/
	down_list = first_link;

	/*Loop until compacted all heap*/ 
	for(;;)
	{
		/*prevent change in globals and block logs while cycling linked list, moving blocks etc*/
		OSSemPend(p_CMM_event, 0, &error);
		
		/*If down_list has become an invalid tag*/
		if( (down_list == last_used_link)||
			(GET_STATE(down_list) == CMM_DISCARDED)||
			(GET_STATE(down_list) == CMM_NOT_USED)||
#ifdef ENABLE_LP64_SUPPORT
			((uintptr_t)down_list >= (uintptr_t)p_top_log))
#else
			((unsigned int)down_list >= (unsigned int)p_top_log) )
#endif /* ENABLE_LP64_SUPPORT */

		{
			/*restart the process from the first link*/
			down_list = first_link;
		}

		/*Find a hole between blocks */
		found_hole = FindHole(&down_list, &hole_size, 0); 

        /*If reached end of list then post semophore, break and return*/
        if (down_list == last_used_link)
        {
		    OSSemPost(p_CMM_event);
		    break;
        }
		/*If hole found*/
		else if(found_hole == TRUE)
		{
			/*Find block to fill hole */
			found_block = FindBlockForHole(&up_list, down_list, hole_size);
			
			/*If possible copy 'up_list' block to hole below 'down_list' block*/ 
			if( (found_block == TRUE)&&
				(GET_STATE(up_list) == CMM_UNLOCKED)&&
				(up_list != down_list) ) 
			{	
				/*move the block to new destination*/
				MoveBlock(down_list, up_list) ;
				
				/* continue compaction process from newly copied block*/
				down_list = TAG_ABOVE(down_list);
			} 
			else
			{
				/*If possible, shuffle 'up_list' block into hole below 'down_list' block  */
				if( GET_STATE(up_list) == CMM_UNLOCKED )
				{
					/*shuffle the block down in memory slightly*/
					ShuffleBlock(down_list);
					
					/* continue compaction process from newly moved block*/
					down_list = TAG_ABOVE(down_list);
				}
			}

			/*post semophore*/
			OSSemPost(p_CMM_event);
		}
	}

	/*If CMM_EVENTS_OUT_USED defined, output event debug string*/
#ifdef CMM_EVENTS_OUT_USED
		OutputEvent(COMPENDOK, request_size, 0);
#endif

	MEM_DIAG_POST_BG_CMPT_TIME_END();
}


/*******************************************************************************
 *
 *  Function Name : Compact
 *  Description   : Defragments memory blocks in heap. Called by request fn
 *					
 *  Parameters    : request_size (memory needed)
 *					*p_hole_start (tag by ref)
 *  Changes       :	linked list 
 *  Returns       : BOOLEAN (result) and 
 *					*p_hole_start (tag of block above suitable allocation position)
 *    
 ******************************************************************************/
BOOLEAN Compact(size_t request_size, BLOCK_LOG **p_hole_start)
{
	BLOCK_LOG *up_list;
	BLOCK_LOG *down_list;
	BOOLEAN found_hole;
	BOOLEAN found_block;
	size_t hole_size;
	size_t unfrag_memory;

	MEM_DIAG_POST_CMPT_TIME_START();

	/*If CMM_EVENTS_OUT_USED defined, output event debug string*/
#ifdef CMM_EVENTS_OUT_USED 
	OutputEvent(COMPST, request_size, 0);
#endif

	perform_compaction = FALSE;
	/*Start from beggining of linked list*/
	down_list = first_link;

	/*Loop until either large enough hole found or until compacted all heap*/ 
	for(;;)
	{
		/*Determine unfrag_memory size*/
		unfrag_memory = GetUnfragSize();
						
		/*Find a hole between blocks*/
		found_hole = FindHole(&down_list, &hole_size, request_size); 
		
		/*If reached end of list*/
		if(found_hole == FALSE)
		{
			/*If unfrag_memory large enough to satisfy request*/
			if(unfrag_memory >= (request_size + BLOCK_LOG_SIZE))
			{
				/*Return Tag associated with bottom block in heap*/
				*p_hole_start = last_used_link;
			
				/*If CMM_EVENTS_OUT_USED defined, output event debug string*/
#ifdef CMM_EVENTS_OUT_USED 
				OutputEvent(COMPENDOK, request_size, 0);
#endif
				return (TRUE);
			}

			/*If CMM_EVENTS_OUT_USED defined, output event debug string*/
#ifdef CMM_EVENTS_OUT_USED
				OutputEvent(COMPENDER, request_size, 0);
#endif
			
			if(perform_compaction == FALSE)
			{
			    /*A large enough hole to fit the request is not available. So try to create one*/
			   perform_compaction = TRUE;
			   down_list = first_link;
			   continue;
			}
			else
			{
			   return (FALSE); 
			}
		}
		
		/*Is hole large enough to satisfy memory request. 
		Also check if there is any free tags available or can one be created*/
		if ( (hole_size >= request_size)
			 &&((unfrag_memory >= BLOCK_LOG_SIZE ) || (last_used_link != last_link)))
		{
			/*Return Tag of block above hole to Request fn*/
			*p_hole_start = TAG_ABOVE(down_list);

			/*If CMM_EVENTS_OUT_USED defined, output event debug string*/
#ifdef CMM_EVENTS_OUT_USED
			OutputEvent(COMPENDOK, request_size, 0);
#endif
			return (TRUE);	
		}

		if((perform_compaction == TRUE) && (down_list != last_used_link))
		{
			/*Find block to fill hole */
			found_block = FindBlockForHole(&up_list, down_list, hole_size);
		
			/*If possible copy 'up_list' block to hole below 'down_list' block*/ 
			if( (found_block == TRUE)&&
				(GET_STATE(up_list) == CMM_UNLOCKED)&&
				(up_list != down_list) ) 
			{	
				MoveBlock(down_list, up_list) ;
			
				/* continue compaction process from newly copied block*/
				down_list = TAG_ABOVE(down_list);
			} 
			else
			{
				/*If possible, shuffle 'up_list' block into hole below 'down_list' block  */
				if( GET_STATE(up_list) == CMM_UNLOCKED )
				{
					ShuffleBlock(down_list);

					/* continue compaction process from newly moved block*/
					down_list = TAG_ABOVE(down_list);
				}
			}
		}
	}
	MEM_DIAG_POST_CMPT_TIME_END();
}


/*******************************************************************************
 *
 *  Function Name : FindHole
 *  Description   : Searches from top of heap down until it either finds a hole 
 *					or reaches the bottom block in the heap.
 *  Parameters    : *p_down_list (presently investigated block)
 *					*p_hole_size (var by ref)
 *  Changes       : None
 *  Returns       : BOOLEAN (rseult of search),*p_hole_size (size of any found hole)
 *    
 ******************************************************************************/
BOOLEAN FindHole(BLOCK_LOG **p_down_list, size_t *p_hole_size, size_t request_size) 
{
	BLOCK_LOG *below_block;
	BOOLEAN found_hole;
	
	/*Loop until find until a suitable hole is found or until reach of linked list*/
	for(;;)
	{
		/*Initialise *p_hole_size to zero*/
		*p_hole_size = 0;

		/*Loop until a hole is found or until reach end of linked list*/
		while( (*p_down_list != last_used_link)&&(*p_hole_size == 0) )
		{			
			/*Check for valid linked list*/
#ifdef _DEBUG
			if( (*p_down_list) != first_link )
			{
				CMMAssert( (TAG_BELOW(TAG_ABOVE(*p_down_list)) == (*p_down_list)),TAGER,1,1);
			}
			if( (*p_down_list)->below != END_OF_LIST)
			{
				CMMAssert( (TAG_ABOVE(TAG_BELOW(*p_down_list)) == (*p_down_list)),TAGER,1,2);
			}
#endif

			below_block = TAG_BELOW(*p_down_list);
			*p_hole_size = (size_t)((*p_down_list)->ptr) - ( (size_t)(below_block->ptr) + below_block->size ) ;
			*p_down_list = below_block; 
		}

        /*If this not compaction, only return if hole large enough to satisfy request*/
		if((*p_hole_size >= request_size)&&(perform_compaction == FALSE))
		{
			/*Hole found*/
			found_hole = TRUE;	
			
			break;
		}/*Else if hole exists and this is compaction then return */
		else if((*p_hole_size != 0)&&(perform_compaction == TRUE))
		{
			/*Hole found*/
			found_hole = TRUE;	 
			break;
		}
		/*Else if reached end of list*/
		if(*p_down_list == last_used_link)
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
 *  Function Name : FindBlockForHole 
 *  Description   : Searches through blocks in heap from the bottom up until 
 *                  it either reaches the top or finds block to fill hole
 *  Parameters    : *p_up_list (investigated block)
 *					down_list ( block above hole), 
 *					hole_size ( size of hole to be filled)
 *  Changes       : None
 *  Returns       : p_up_list (tag of suitable block to fill hole)
 *    
 ******************************************************************************/
BOOLEAN FindBlockForHole(BLOCK_LOG **p_up_list, BLOCK_LOG *down_list, size_t hole_size)
{
	BLOCK_LOG *above_block;
	BOOLEAN found_block;

	/*Start from bottom block in heap*/
	*p_up_list = last_used_link;	

	/*Loop until block found to fill hole or reached end of linked list*/
	for(;;)
	{

		/*Check for valid linked list*/
#ifdef _DEBUG

        CMMAssert( (TAG_ABOVE(*p_up_list) != *p_up_list),TAGER,6,3);
        CMMAssert( (TAG_BELOW(*p_up_list) != *p_up_list),TAGER,6,3);

		if( (*p_up_list) != first_link )
		{
			CMMAssert( (TAG_BELOW(TAG_ABOVE(*p_up_list)) == (*p_up_list)),TAGER,1,3);
		}
		if( TAG_BELOW(*p_up_list) != end_of_list_ptr)
		{
			CMMAssert( (TAG_ABOVE(TAG_BELOW(*p_up_list)) == (*p_up_list)),TAGER,1,4);
		}

#endif

		/* If block will fill hole and is unlocked*/
		if( ((*p_up_list)->size < hole_size)&&
			(GET_STATE(*p_up_list) == CMM_UNLOCKED)  )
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
		above_block = TAG_ABOVE(*p_up_list);
		*p_up_list = above_block;

	}

	return (found_block);
}

/*******************************************************************************
 *
 *  Function Name : MoveBlock
 *  Description   : Moves block with tag ;'source' to the hole above the block
 *					with tag ; 'below_hole'. If in background, different execution path!
 *  Parameters    : below_hole (tag of block below hole)
 *					source (tag of block to be moved to hole)
 *  Changes       : linked list
 *  Returns       : BOOLEAN result
 *    
 ******************************************************************************/
BOOLEAN MoveBlock(BLOCK_LOG *below_hole, BLOCK_LOG *source)  
{
	size_t source_size;
	UBYTE *copy_start;
	UBYTE *source_start;
	BLOCK_LOG *above_hole;
	BLOCK_LOG *above_source;
	BLOCK_LOG *below_source;

	MEM_DIAG_POST_MOVBLK_TIME_START();

	/*Initialise local vars*/
	above_hole = TAG_ABOVE(below_hole);
	above_source = TAG_ABOVE(source);
	below_source = TAG_BELOW(source);
	source_size = source->size;
	source_start = (UBYTE *)(source->ptr);

	/*Copy from source to hole*/
	copy_start = (UBYTE*)(above_hole->ptr) - source_size;
	memcpy(copy_start, source_start, source_size);

	/*if DEBUG, set old source memory area to special value*/
#ifdef _DEBUG
	memset(source_start, COMPACT_SET, source_size);
#endif

	/*Make 'source' log now point to beginning of copied block*/
	source->ptr = copy_start;
	
	/*if 'source' is no longer going to be last used log, update last_used_link*/
	if( (source == last_used_link)&&(above_source != above_hole) )
	{
		last_used_link = above_source;
	}

	/*if 'source' is no longer going to be last log, update last_link*/
	if( (source == last_link)&&(above_source != above_hole) )
	{
		last_link = above_source;
		last_link->below = END_OF_LIST;
	}

	/*Remove 'source' from list*/
	above_source->below = GET_OFFSET(below_source);
	if(below_source != end_of_list_ptr)
	{
		below_source->above = GET_OFFSET(above_source);
	}

	/*Re-enter 'source' into new position in linked list*/
	source->above = GET_OFFSET(above_hole);
	source->below = GET_OFFSET(below_hole);
	above_hole->below = GET_OFFSET(source);
	below_hole->above = GET_OFFSET(source);

	MEM_DIAG_POST_MOVBLK_TIME_END();
	return (TRUE);
}


/*******************************************************************************
 *
 *  Function Name : ShuffleBlock
 *  Description   : Similar to 'MoveBlock' except called when ; 
 *					hole_size < source_size. 
 *  Parameters    : source (tag of block to be shuffled)
 *  Changes       : linked list globals
 *  Returns       : BOOLEAN result
 *    
 ******************************************************************************/
BOOLEAN ShuffleBlock(BLOCK_LOG *source)
{
	size_t source_size;
	UBYTE *copy_start;
	UBYTE *source_end;
	BLOCK_LOG *above_hole;
	unsigned int offset;

	MEM_DIAG_POST_SFLBLK_TIME_START();

	/*Initialise local vars*/
	above_hole = TAG_ABOVE(source);
	source_size = source->size;
	source_end = (UBYTE *)(source->ptr) + source_size ;
	copy_start = (UBYTE *)(above_hole->ptr);

	/*Shuffle block in to hole*/
	for(offset = 1 ; offset <= source_size ; offset++)
	{
		*( copy_start - offset ) = *( source_end - offset );

		/*If DEBUG, set source to special value to indicate compaction occured here*/
#ifdef _DEBUG
		*(source_end - offset) = COMPACT_SET;
#endif

	}

	/*Update source log*/
	source->ptr = (UBYTE*)(above_hole->ptr) - source_size;

	MEM_DIAG_POST_SFLBLK_TIME_END();
	return (TRUE);
}


