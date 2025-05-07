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
*  File Name           : MOwner.c
*  Author              : LokeshB
*  Originated          :
*
*  Description         : change ownership of a memory block within partition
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
static STATUS CMIMemoryBecomeOwnerInPartition(PARTITION_TAG *in_p_tag, MEMORY_TAG tag_in);


/*******************************************************************************
 *
 *  Function Name : CMIMemoryBecomeOwnerInPartition
 *  Description   : Called by task which wishes to become owner of block described
 *					by the passed tag.
 *  Parameters    : in_p_tag (describing partition tag)
 *					tag; describing block
 *  Returns       : STATUS
 *    
 ******************************************************************************/
static STATUS CMIMemoryBecomeOwnerInPartition(PARTITION_TAG *in_p_tag, MEMORY_TAG tag_in)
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

/*****************************Debug traps**************************************/
#ifdef _DEBUG
	/*Check for valid block state*/
	CMMAssert((	(GET_STATE(tag) == CMM_LOCKED)||
				(GET_STATE(tag) == CMM_UNLOCKED)||
				(GET_STATE(tag) == CMM_DISCARDED) ),TAGER,4,1);
	
	/*Check for valid linked list if block not discarded*/
	if( GET_STATE(tag) != CMM_DISCARDED )
	{
		CMMAssert( (TAG_BELOW_IN_PARTITION(p_head, TAG_ABOVE_IN_PARTITION(p_head, tag)) == tag), TAGER,4,2 );
		if (tag->below != END_OF_LIST)
		{
			CMMAssert( (TAG_ABOVE_IN_PARTITION(p_head, TAG_BELOW_IN_PARTITION(p_head, tag)) == tag), TAGER,4,3 );
		}
			
		/*check footer has not been overflowed into if block not discarded*/
		for(i = 0; i < FOOTER_SIZE; i++)
		{
			CMMAssert( (*( (UBYTE*)(tag->ptr) + i) == FOOTER_SET),OVFLER,4,1);
		}

		/*check header has not been overflowed into if block not discarded*/
		for(i=1; i<(HEADER_SIZE + 1); i++)
		{
			CMMAssert( (*( (UBYTE*)(tag->ptr) + tag->size - i) == HEADER_SET),UNFLER,4,1);
		}
	}
	else /*Block must have been discarded, verify this*/
	{
		CMMAssert(	((tag->above == DISCARDED_OFFSET)&&
					(tag->below == DISCARDED_OFFSET)&&
					(tag->size == 0)), TAGER,4,4  );
	}
	
#endif /*(_DEBUG)*/
/****************************************************************************/
	
	/*Check block not discarded*/
	if(GET_STATE(tag) == CMM_DISCARDED) 
	{
		return (MEMORY_DISCARDED);
	}

	/*Pend CMM semophore*/
	OSSemPend(p_head->p_CMM_event, 0, &error);
	assert(error == OS_NO_ERR);

/*If debug, collect stats before tag->owner changes*/
#ifdef _DEBUG
	StatCollectInPartition(in_p_tag, STAT_OWNER,tag); 
#endif

	/*Set Log*/
	SET_OWNER(tag, OSGetTaskID());

	OSSemPost(p_head->p_CMM_event);
	return (OK);
}


