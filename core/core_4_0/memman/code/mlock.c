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
*  File Name           : MLock.c
*  Author              : LokeshB
*  Originated          :
*
*  Description         : Locks and Unlocks memory blocks within partition.
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   lokeshb  $$Date:   Mar 22 2007 18:25:30  $
*
******************************************************************************/

#include <assert.h>
#include "type.h"
#include "apitype.h"
#include "ucos.h"

#include "cmm_int.h"
#include "cmi_cmm.h"
#include "cmm_part.h"


/*******************************************************************************
 *
 *  Function Name : CMIMemoryLockInPartition
 *  Description   : Core : Locks block, preventing its discard and movement. 
 *					Returns pointer to beginning of the block
 *  Parameters    : in_p_tag (partition tag)
 *					tag (describing allocated block)
 *					point (pointer to pointer)
 *  Returns       : *point (pointer to present location of block)  
 *
 ******************************************************************************/
STATUS CMIMemoryLockInPartition(PARTITION_TAG in_p_tag, MEMORY_TAG tag_in, void **point)
{
	PARTITION_BLOCK *p_head;
	UBYTE error;
	BLOCK_LOG *tag;
	
#ifdef _DEBUG
	USHORT i;
#endif

	/*cast void* to BLOCK_LOG* */
	tag = (BLOCK_LOG*)tag_in;
	p_head = (PARTITION_BLOCK *)in_p_tag;

	/*Pend CMM semophore*/
	OSSemPend(p_head->p_CMM_event, 0, &error);
	assert(error == OS_NO_ERR);

/*****************************Debug traps**************************************/
#ifdef _DEBUG

/*Check for valid block state*/
	CMMAssert((	(GET_STATE(tag) == CMM_LOCKED)||
				(GET_STATE(tag) == CMM_UNLOCKED)||
				(GET_STATE(tag) == CMM_DISCARDED) ),TAGER,3,1);
	
/*Check for valid linked list only if block not discarded*/
	if( GET_STATE(tag) != CMM_DISCARDED )
	{
	    CMMAssert( (TAG_ABOVE_IN_PARTITION(p_head, tag) != tag),TAGER,6,3);
        CMMAssert( (TAG_BELOW_IN_PARTITION(p_head, tag) != tag),TAGER,6,3);

		CMMAssert( (TAG_BELOW_IN_PARTITION(p_head, TAG_ABOVE_IN_PARTITION(p_head, tag)) == tag), TAGER,3,2 );
		if (tag->below != END_OF_LIST)
		{
			CMMAssert( (TAG_ABOVE_IN_PARTITION(p_head, TAG_BELOW_IN_PARTITION(p_head, tag)) == tag), TAGER,3,3 );
		}
	
		/*Check for valid lock count if block not discarded*/
		CMMAssert((GET_LOCK_COUNT(tag) < MAX_LOCK_COUNT),LCRER,3,1);

		/*check footer has not been overflowed into if block not discarded*/
		for(i = 0; i < FOOTER_SIZE; i++)
		{
			CMMAssert( (*( (UBYTE*)(tag->ptr) + i) == FOOTER_SET),OVFLER,3,1);
		}
		
		/*check header has not been overflowed into if block not discarded */
		for(i=1; i<(HEADER_SIZE + 1); i++)
		{
			CMMAssert( (*( (UBYTE*)(tag->ptr) + tag->size - i) == HEADER_SET),UNFLER,3,1);
		}
	}
	else /*Block must have been discarded, verify this*/
	{
		CMMAssert((	(tag->above == DISCARDED_OFFSET)&&
					(tag->below == DISCARDED_OFFSET)&&
					(tag->size == 0) ), TAGER,3,4  );
	}

#endif
/******************************************************************************/

	/*Check block not discarded*/
	if(GET_STATE(tag) == CMM_DISCARDED) 
	{
		(*point) = NULL;
        OSSemPost( p_head->p_CMM_event );
		return (MEMORY_DISCARDED);
	}

	/*If debug, collect stats before tag->state changes*/
#ifdef _DEBUG
	StatCollectInPartition(in_p_tag, STAT_LOCK,tag);
#endif

	/*If block is unlocked*/ 
	if(GET_STATE(tag) == CMM_UNLOCKED)
	{
		/*update discard_size array*/
		p_head->discard_size[ GET_DISCARD(tag) ] -= tag->size;

		/*Set Log*/
		SET_STATE(tag, CMM_LOCKED);
	}

	/*Increment lock count*/

	SET_LOCK_COUNT( tag, (GET_LOCK_COUNT(tag) + 1));

	/*If debug, return pointer to byte above footer*/
#ifdef _DEBUG
	*point = (UBYTE*)(tag->ptr) + FOOTER_SIZE; 
#else
	*point = tag->ptr;
#endif

	OSSemPost( p_head->p_CMM_event );

	return (OK);
}


/*******************************************************************************
 *
 *  Function Name : CMIMemoryUnlockInPartition
 *  Description   : Core : Allows effective compaction and efficient requests by
 *					permitting block movement and discarding.
 *  Parameters    : in_p_tag (partition tag)
 *					tag ( describing block )         
 *  Returns       : STATUS result
 *    
 ******************************************************************************/
STATUS CMIMemoryUnlockInPartition( PARTITION_TAG in_p_tag, MEMORY_TAG tag_in )
{
	PARTITION_BLOCK *p_head;
	UBYTE error;
	BLOCK_LOG *tag;
	
#ifdef _DEBUG
	USHORT i;
#endif

	/*cast void* to BLOCK_LOG* */
	tag = (BLOCK_LOG*)tag_in;
p_head = (PARTITION_BLOCK *)in_p_tag;

	/*Pend CMM semophore*/
	OSSemPend(p_head->p_CMM_event, 0, &error);
	assert(error == OS_NO_ERR);

/*****************************Debug traps**************************************/
#ifdef _DEBUG
	/*if block not discarded*/
	if( GET_STATE(tag) != CMM_DISCARDED )
	{
        CMMAssert( (TAG_ABOVE_IN_PARTITION(p_head, tag) != tag),TAGER,6,3);
        CMMAssert( (TAG_BELOW_IN_PARTITION(p_head, tag) != tag),TAGER,6,3);
	 
		/*check for valid linked list*/
		CMMAssert( (TAG_BELOW_IN_PARTITION(p_head, TAG_ABOVE_IN_PARTITION(p_head, tag)) == tag), TAGER,3,5 );
		if (tag->below != END_OF_LIST)
		{
			CMMAssert( (TAG_ABOVE_IN_PARTITION(p_head, TAG_BELOW_IN_PARTITION(p_head, tag)) == tag), TAGER,3,6 );
		}
			
		/*Check for valid lock count if block not discarded*/
		CMMAssert((GET_LOCK_COUNT(tag) != 0),LCRER,3,2);

		/*check footer has not been overflowed into if block not discarded*/
		for(i = 0; i < FOOTER_SIZE; i++)
		{
			CMMAssert( (*( (UBYTE*)(tag->ptr) + i) == FOOTER_SET),OVFLER,3,2);
		}

		/*check header has not been overflowed into if block not discarded */
		for(i=1; i<(HEADER_SIZE + 1); i++)
		{
			CMMAssert( (*( (UBYTE*)(tag->ptr) + tag->size - i) == HEADER_SET),UNFLER,3,2);
		}
	}
	else /*Block must have been discarded, verify this*/
	{
		CMMAssert(	((tag->above == DISCARDED_OFFSET)&&
					(tag->below == DISCARDED_OFFSET)&&
					(tag->size == 0)), TAGER,3,7  );
	}

#endif	
/*****************************************************************************/
	
	/*Check block not discarded*/
	if(GET_STATE(tag) == CMM_DISCARDED) 
	{
        OSSemPost( p_head->p_CMM_event );
		return (MEMORY_DISCARDED);
	}

	/*Decrement lock count*/
	SET_LOCK_COUNT( tag, (GET_LOCK_COUNT(tag) - 1) );
	
	/*If lock count is now zero*/ 
	if(GET_LOCK_COUNT(tag) == 0)
	{	
		/*update discard_size array*/
		p_head->discard_size[ GET_DISCARD(tag) ] += tag->size;

		/*Set state to CMM_UNLOCKED*/
		SET_STATE(tag, CMM_UNLOCKED);
	}

	/*If debug, collect stats after tag->state changes*/
	#ifdef _DEBUG
	StatCollectInPartition(in_p_tag, STAT_UNLOCK,tag); 
	#endif

	OSSemPost( p_head->p_CMM_event );
	return (OK);
}

