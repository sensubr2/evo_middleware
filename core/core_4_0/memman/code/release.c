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
*  File Name           : release.c
*  Author              : Nick Howroyd
*  Originated          :
*
*  Description         :Releases an allocated memory block.
*                      :See Tech Pubs 1134
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.9  $$Author:   vimaladhithank  $$Date:   Apr 20 2007 13:46:22  $
*
******************************************************************************/

/* ANSI includes */
#include <assert.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"

/* Intermodule includes */
#include "cmi_cmm.h"

/* Intramodule includes */
#include "cmm_int.h"
#include "apixdbg.h"
#include "coredbg.h"
#include "cmm_stat.h"

/*******************************************************************************
 *
 *  Function Name : DecrementModuleUsageCount
 *  Description   : Decrements module memory usage of particular module
 *
 *  Parameters    : size - size to be decremented
 *                  module - the module to which the memory belongs to
 *
 *  Changes       : None
 *  Returns       : module id
 *
 ******************************************************************************/
void DecrementModuleUsageCount(ULONG size, MEMORY_MODULE module)
{
	/* safe check added, found while investigating CQ608034 - Astro DMT */
	if ((module >= APP_AND_ENG_MODULE) && (module <= UNKNOWN_MODULE))
	{
		if(module_memory_usage[module] >= size)
		{
			module_memory_usage[module] -= size;
		}
		else
		{
			module_memory_usage[module] = 0;
		}
	}
}

/*******************************************************************************
 *
 *  Function Name : CMIMemoryRelease
 *  Description   : Core :Frees the memory block and places the corresponding log
 *                  ( now CMM_NOT_USED) at the end of the linked list
 *  Parameters    : tag ( describing block)
 *  Changes       : linked list, total_free_memory, discard_size
 *  Returns       : STATUS result
 *
 ******************************************************************************/
#ifdef CMI_SAFE_MEM_CHECK
STATUS CMIMemoryRelease_Debug(MEMORY_TAG *tag_in, char* file_name, ULONG line_no)
#else
STATUS CMIMemoryRelease(MEMORY_TAG *tag_in)
#endif
{
    BLOCK_LOG *above_block;
    BLOCK_LOG *below_block;
    BLOCK_LOG *target;
    UBYTE error;
#ifdef _DEBUG
    USHORT i;
#endif
    BLOCK_LOG *tag;
    STATUS status = ERROR;

    MEM_USAGE_STAT_DBG_DEF_PTN("ThreadId{Krnl[%lu]ucos[%u]} Time[%lu] IN tag_in[0x%X]*tag_in[0x%X]", pthread_self(), OSGetTaskID(), OSTimeGet(),
        tag_in, *tag_in );

    do
    {
        /*cast void* to BLOCK_LOG* */
        tag = (BLOCK_LOG*)(*tag_in);

        status = CMITagValid(tag);
#ifdef CMI_SAFE_MEM_CHECK
        status |= CMIMemorySafeCheck(file_name, line_no, tag, TRUE);
#endif
        if(status != OK)
        {
            break;
        }

        /*Pend CMM semophore*/
        OSSemPend(p_CMM_event, 0, &error);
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

            CMMAssert( (TAG_ABOVE(tag) != tag),TAGER,6,3);
            CMMAssert( (TAG_BELOW(tag) != tag),TAGER,6,3);

            CMMAssert( (TAG_BELOW(TAG_ABOVE(tag)) == tag), TAGER,6,2 );
            if( tag->below != END_OF_LIST )
            {
                CMMAssert( (TAG_ABOVE(TAG_BELOW(tag)) == tag),TAGER,6,3);
            }

            /*Check for valid ownership if block not discarded*/
            /*CMMAssert( (GET_OWNER(tag) == OSGetTaskID()),OWNERER,6,1);*/

        }
        else /*Block must have been discarded, verify this*/
        {
            CMMAssert(  ((tag->above == DISCARDED_OFFSET)&&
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
            last_link->below = GET_OFFSET(tag);
            tag->above = GET_OFFSET(last_link);
            tag->below = END_OF_LIST;
            last_link = tag;

            /*Set passed tag to NULL*/
            *tag_in = NULL;

            OSSemPost(p_CMM_event);
            status = OK;
            break;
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
        StatCollect(STAT_RELEASE, tag);

        /*Set contents to RELEASE_SET*/
        memset(tag->ptr, RELEASE_SET, tag->size);

#endif

        /*If log is the last used in linked list then no need to move it */
        if(tag == last_used_link)
        {
            /*tag's above block is now the last_used_link*/
            last_used_link = TAG_ABOVE(last_used_link);
        }
        else
        {
            /*Remove log from present position in linked list*/
            above_block = TAG_ABOVE(tag);
            below_block = TAG_BELOW(tag);
            above_block->below = GET_OFFSET(below_block);
            below_block->above = GET_OFFSET(above_block);

            /*Place log at very end of linked list*/
            last_link->below = GET_OFFSET(tag);
            tag->above = GET_OFFSET(last_link);
            tag->below = END_OF_LIST;
            last_link = tag;
        }

        /*If block not CMM_UNLOCKED update discard_size array*/
        if( GET_STATE(tag) == CMM_UNLOCKED )
        {
            discard_size[ GET_DISCARD(tag) ] -= tag->size;
        }

        /*Set Log and globals*/
        total_free_memory += tag->size;
        DecrementModuleUsageCount(tag->size, tag->module_owner);
        SET_STATE(tag, CMM_NOT_USED);

        /*Set passed tag to NULL*/
        *tag_in = NULL;

    /*Destroy existence of unused top-logs (addition made 10/2/98)*/

        target = p_top_log - 1;

        /*Loop while no further CMM_NOT_USED top logs*/
        while(GET_STATE(target) == CMM_NOT_USED)
        {
            /*Remove unused top log target from linked list*/

            above_block = TAG_ABOVE(target);
            below_block = TAG_BELOW(target);
            DecrementModuleUsageCount(BLOCK_LOG_SIZE, target->module_owner);
            /*set the unused log's content to a special value indicating it has been destroyed*/
            memset((void*)target, DESTROY_LOG_SET, BLOCK_LOG_SIZE);

            /* If target was last in linked list then update last_link*/
            if(target == last_link)
            {
                last_link = above_block;
                above_block->below = END_OF_LIST;
            }
            else
            /*If target was not last in linked list then update adjecent block logs*/
            {
                above_block->below = GET_OFFSET(below_block);
                below_block->above = GET_OFFSET(above_block);
            }

            /*Shrink top_log*/
            p_top_log -= 1;

            /*Update total_free_memory*/
            total_free_memory += BLOCK_LOG_SIZE;

            /*Locate New target*/
            target = p_top_log - 1;
        }

        OSSemPost( p_CMM_event);
    }while(FALSE);

    return (status);
}


