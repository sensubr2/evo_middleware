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
*  File Name           : MSetdisc.c
*  Author              : LokeshB
*  Originated          :
*
*  Description         : Internal CMM header file.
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

/*Function Prototypes*/
static STATUS CMIMemorySetDiscardInPartition(PARTITION_TAG *in_p_tag, MEMORY_TAG tag_in, UBYTE new_discard);
static STATUS CMIMemoryGetDiscardInPartition(PARTITION_TAG *in_p_tag, MEMORY_TAG tag_in, UBYTE *discard);


/*******************************************************************************
 *
 *  Function Name : CMIMemorySetDiscardInPartition
 *  Description   : Allows the discard level of a memory block to be changed
 *  Parameters    : in_p_tag (describing partition tag)
 *					tag ( describing block),
 *					new_discrd ( new discard level)        
 *  Returns       : STATUS result 
 *    
 ******************************************************************************/
static STATUS CMIMemorySetDiscardInPartition(PARTITION_TAG *in_p_tag, MEMORY_TAG tag_in, UBYTE new_discard)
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

/*****************************Debug traps*************************************/	
#ifdef _DEBUG

	/*Check for valid discard level*/
	CMMAssert((new_discard <= MAX_DISCARD), DISCRER, 0, new_discard);

	/*Check for valid blcok state*/
	CMMAssert( ((GET_STATE(tag) == CMM_LOCKED)||
				(GET_STATE(tag) == CMM_UNLOCKED)||
				(GET_STATE(tag) == CMM_DISCARDED) ),TAGER,8,1);
	
	/*Check for valid linked list if block not discarded*/
	if( GET_STATE(tag) != CMM_DISCARDED )
	{
		CMMAssert( (TAG_BELOW_IN_PARTITION(p_head, TAG_ABOVE_IN_PARTITION(p_head, tag)) == tag),TAGER,8,2);
		if (tag->below != END_OF_LIST)
		{
			CMMAssert( (TAG_ABOVE_IN_PARTITION(p_head, TAG_BELOW_IN_PARTITION(p_head, tag)) == tag), TAGER,8,3 );
		}
		
		/*check footer has not been overflowed into if block not discarded*/
		for(i = 0; i < FOOTER_SIZE; i++)
		{
			CMMAssert( (*( (UBYTE*)(tag->ptr) + i) == FOOTER_SET),OVFLER,8,1);
		}

		/*check header has not been overflowed into if block not discarded*/
		for(i=1; i<(HEADER_SIZE + 1); i++)
		{
			CMMAssert( (*( (UBYTE*)(tag->ptr) + tag->size - i) == HEADER_SET),UNFLER,8,1);
		}
	}
	else /*Block must have been discarded, verify this*/
	{
		CMMAssert(	((tag->above == DISCARDED_OFFSET)&&
					(tag->below == DISCARDED_OFFSET)&&
					(tag->size == 0)), TAGER,8,4  );
	}


#endif /*(_DEBUG)*/
/*******************************************************************************/

	/*Check block has not discarded*/
	if(GET_STATE(tag) == CMM_DISCARDED)
	{
		return (MEMORY_DISCARDED);
	}
	
	/*Pend CMM semophore*/
	OSSemPend(p_head->p_CMM_event, 0, &error);
	assert(error == OS_NO_ERR);
	
	/*If block is unlocked update discard_size array*/
	if(GET_STATE(tag) == CMM_UNLOCKED)
	{
		p_head->discard_size[GET_DISCARD(tag)] -= tag->size;
		p_head->discard_size[new_discard] += tag->size;
	}

	/*Set log*/
	SET_DISCARD(tag, new_discard);
	OSSemPost(p_head->p_CMM_event);
	return (OK);
}

/*******************************************************************************
 *
 *  Function Name : CMIGetDiscardInPartition
 *  Description   : Returns the discard level of the block decsribed by the passed tag
 *  Parameters    : in_p_tag (partition tag)
 *					tag ( describing block)
 *					*discard ( pointer to var)
 *  Returns       : STATUS result and *discard (present discard level of block)
 *    
 ******************************************************************************/
static STATUS CMIMemoryGetDiscardInPartition(PARTITION_TAG *in_p_tag, MEMORY_TAG tag_in, UBYTE *discard)
{
	PARTITION_BLOCK *p_head;
	BLOCK_LOG *tag;
#ifdef _DEBUG
	USHORT i;
#endif

	/*cast void* to BLOCK_LOG* */
	tag = (BLOCK_LOG*)tag_in;
	p_head = (PARTITION_BLOCK *)in_p_tag;

/*****************************Debug traps**************************************/	
#ifdef _DEBUG

	/*Check for valid blcok state*/
	CMMAssert((	(GET_STATE(tag) == CMM_LOCKED)||
				(GET_STATE(tag) == CMM_UNLOCKED)||
				(GET_STATE(tag) == CMM_DISCARDED) ),TAGER,8,5);

/*Check for valid linked list if block not discarded*/
	if( GET_STATE(tag) != CMM_DISCARDED )
	{
		CMMAssert( (TAG_BELOW_IN_PARTITION(p_head, TAG_ABOVE_IN_PARTITION(p_head, tag)) == tag),TAGER,8,6);
		if (tag->below != END_OF_LIST)
		{
			CMMAssert( (TAG_ABOVE_IN_PARTITION(p_head, TAG_BELOW_IN_PARTITION(p_head, tag)) == tag), TAGER,8,7);
		}

		/*check footer has not been overflowed into if block not discarded*/
		for(i = 0; i < FOOTER_SIZE; i++)
		{
			CMMAssert( (*( (UBYTE*)(tag->ptr) + i) == FOOTER_SET),OVFLER,8,1);
		}

		/*check header has not been overflowed into if block not discarded*/
		for(i=1; i<(HEADER_SIZE + 1); i++)
		{
			CMMAssert( (*( (UBYTE*)(tag->ptr) + tag->size - i) == HEADER_SET),UNFLER,8,1);
		}
	}
	else /*Block must have been discarded, verify this*/
	{
		CMMAssert(( (tag->above == DISCARDED_OFFSET)&&
					(tag->below == DISCARDED_OFFSET)&&
					(tag->size == 0) ), TAGER,8,8  );
	}

#endif
/*****************************************************************************/

	/*Check block not discarded*/
	if(GET_STATE(tag) == CMM_DISCARDED)
	{
		return (MEMORY_DISCARDED);
	}

	/*Return discard level*/
	*discard = GET_DISCARD(tag);

	return (OK);
}


