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
*  File Name           : setdisc.c
*  Author              : Nick Howroyd
*  Originated          : 
*
*  Description         :Changes discard level / Retrieves discard level.
*                      :See Tech Pubs 1134
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.7  $$Author:   PARSONSI  $$Date:   19 Dec 2000 16:21:46  $
*
******************************************************************************/

#include <assert.h>
#include "type.h"
#include "apitype.h"
#include "ucos.h"
#include "cmm_int.h"
#include "cmi_cmm.h"


/*******************************************************************************
 *
 *  Function Name : CMIMemorySetDiscard
 *  Description   : Allows the discard level of a memory block to be changed
 *					
 *  Parameters    : tag ( describing block),
 *					new_discrd ( new discard level)        
 *  Changes       : tag's log
 *  Returns       : STATUS result 
 *    
 ******************************************************************************/
STATUS CMIMemorySetDiscard(MEMORY_TAG tag_in, UBYTE new_discard)
{
	UBYTE error;
	BLOCK_LOG *tag;
#ifdef _DEBUG
	USHORT i;
#endif

	/*cast void* to BLOCK_LOG* */
	tag = (BLOCK_LOG*)tag_in;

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
		CMMAssert( (TAG_BELOW(TAG_ABOVE(tag)) == tag),TAGER,8,2);
		if (tag->below != END_OF_LIST)
		{
			CMMAssert( (TAG_ABOVE(TAG_BELOW(tag)) == tag), TAGER,8,3 );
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
	OSSemPend(p_CMM_event, 0, &error);
	assert(error == OS_NO_ERR);
	
	/*If block is unlocked update discard_size array*/
	if(GET_STATE(tag) == CMM_UNLOCKED)
	{
		discard_size[GET_DISCARD(tag)] -= tag->size;
		discard_size[new_discard] += tag->size;
	}

	/*Set log*/
	SET_DISCARD(tag, new_discard);
	OSSemPost(p_CMM_event);
	return (OK);
}

/*******************************************************************************
 *
 *  Function Name : CMIGetDiscard
 *  Description   : Returns the discard level of the block decsribed by the passed tag
 *					
 *  Parameters    : tag ( describing block)
 *					*discard ( pointer to var)
 *  Changes       : None
 *  Returns       : STATUS result and *discard (present discard level of block)
 *    
 ******************************************************************************/
STATUS CMIMemoryGetDiscard(MEMORY_TAG tag_in, UBYTE *discard)
{
	BLOCK_LOG *tag;
#ifdef _DEBUG
	USHORT i;
#endif

	/*cast void* to BLOCK_LOG* */
	tag = (BLOCK_LOG*)tag_in;

/*****************************Debug traps**************************************/	
#ifdef _DEBUG

	/*Check for valid blcok state*/
	CMMAssert((	(GET_STATE(tag) == CMM_LOCKED)||
				(GET_STATE(tag) == CMM_UNLOCKED)||
				(GET_STATE(tag) == CMM_DISCARDED) ),TAGER,8,5);

/*Check for valid linked list if block not discarded*/
	if( GET_STATE(tag) != CMM_DISCARDED )
	{
		CMMAssert( (TAG_BELOW(TAG_ABOVE(tag)) == tag),TAGER,8,6);
		if (tag->below != END_OF_LIST)
		{
			CMMAssert( (TAG_ABOVE(TAG_BELOW(tag)) == tag), TAGER,8,7);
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



