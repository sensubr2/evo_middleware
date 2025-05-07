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
*  File Name           : lock.c
*  Author              : Nick Howroyd
*  Originated          :
*
*  Description         :Locks and Unlocks allocated memory blocks.
*                      :See Tech Pubs 1134
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.9  $$Author:   WILLETD  $$Date:   May 27 2002 11:21:12  $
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
#include "apixdbg.h"
/* Intermodule includes */
#include "cmi_cmm.h"

/* Intramodule includes */
#include "cmm_int.h"
#include "coredbg.h"


/*******************************************************************************
 *
 *  Function Name : CMIMemoryLock
 *  Description   : Core : Locks block, preventing its discard and movement.
 *                  Returns pointer to beginning of the block
 *  Parameters    : tag (describing allocated block)
 *                  point (pointer to pointer)
 *  Changes       : tag's log, discard_size
 *  Returns       : *point (pointer to present location of block)
 *
 ******************************************************************************/
#ifdef CMI_SAFE_MEM_CHECK
STATUS CMIMemoryLock_Debug(MEMORY_TAG tag_in, void **point, char* file_name, ULONG line_no)
#else
STATUS CMIMemoryLock( MEMORY_TAG tag_in, void **point)
#endif
{
    UBYTE error;
    BLOCK_LOG *tag;
#ifdef _DEBUG
    USHORT i;
#endif
    STATUS status = ERROR;

    do
    {
        /*cast void* to BLOCK_LOG* */
        tag = (BLOCK_LOG*)tag_in;

        status = CMITagValid(tag);
#ifdef CMI_SAFE_MEM_CHECK
        status |= CMIMemorySafeCheck(file_name, line_no, tag_in, TRUE);
#endif
        if(status != OK)
        {
            break;
        }

        /*Pend CMM semophore*/
        OSSemPend(p_CMM_event, 0, &error);
        assert(error == OS_NO_ERR);

/*****************************Debug traps**************************************/
#ifdef _DEBUG

    /*Check for valid block state*/
        CMMAssert(( (GET_STATE(tag) == CMM_LOCKED)||
                    (GET_STATE(tag) == CMM_UNLOCKED)||
                    (GET_STATE(tag) == CMM_DISCARDED) ),TAGER,3,1);

    /*Check for valid linked list only if block not discarded*/
        if( GET_STATE(tag) != CMM_DISCARDED )
        {
            CMMAssert( (TAG_ABOVE(tag) != tag),TAGER,6,3);
            CMMAssert( (TAG_BELOW(tag) != tag),TAGER,6,3);

            CMMAssert( (TAG_BELOW(TAG_ABOVE(tag)) == tag), TAGER,3,2 );
            if (tag->below != END_OF_LIST)
            {
                CMMAssert( (TAG_ABOVE(TAG_BELOW(tag)) == tag), TAGER,3,3 );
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
            CMMAssert(( (tag->above == DISCARDED_OFFSET)&&
                        (tag->below == DISCARDED_OFFSET)&&
                        (tag->size == 0) ), TAGER,3,4  );
        }

#endif
/******************************************************************************/

        /*Check block not discarded*/
        if(GET_STATE(tag) == CMM_DISCARDED)
        {
            (*point) = NULL;
            OSSemPost( p_CMM_event );
            status = MEMORY_DISCARDED;
            break;
        }

        /*If debug, collect stats before tag->state changes*/
#ifdef _DEBUG
        StatCollect(STAT_LOCK,tag);
#endif

        /*If block is unlocked*/
        if(GET_STATE(tag) == CMM_UNLOCKED)
        {
            /*update discard_size array*/
            discard_size[ GET_DISCARD(tag) ] -= tag->size;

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

        OSSemPost( p_CMM_event );
    }while(FALSE);

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : CMIMemoryUnlock
 *  Description   : Core : Allows effective compaction and efficient requests by
 *                  permitting block movement and discarding.
 *  Parameters    : tag ( describing block )
 *  Changes       : tag's log, discrd_size
 *  Returns       : STATUS result
 *
 ******************************************************************************/
#ifdef CMI_SAFE_MEM_CHECK
STATUS CMIMemoryUnlock_Debug(MEMORY_TAG tag_in, char* file_name, ULONG line_no)
#else
STATUS CMIMemoryUnlock( MEMORY_TAG tag_in )
#endif
{
    UBYTE error;
    BLOCK_LOG *tag;
#ifdef _DEBUG
    USHORT i;
#endif
    STATUS status = ERROR;


    do
    {
        /*cast void* to BLOCK_LOG* */
        tag = (BLOCK_LOG*)tag_in;

        status = CMITagValid(tag);
#ifdef CMI_SAFE_MEM_CHECK
        status |= CMIMemorySafeCheck(file_name, line_no, tag_in, TRUE);
#endif
        if(status != OK)
        {
            break;
        }

        /*Pend CMM semophore*/
        OSSemPend(p_CMM_event, 0, &error);
        assert(error == OS_NO_ERR);

/*****************************Debug traps**************************************/
#ifdef _DEBUG
        /*if block not discarded*/
        if( GET_STATE(tag) != CMM_DISCARDED )
        {
            CMMAssert( (TAG_ABOVE(tag) != tag),TAGER,6,3);
            CMMAssert( (TAG_BELOW(tag) != tag),TAGER,6,3);

            /*check for valid linked list*/
            CMMAssert( (TAG_BELOW(TAG_ABOVE(tag)) == tag), TAGER,3,5 );
            if (tag->below != END_OF_LIST)
            {
                CMMAssert( (TAG_ABOVE(TAG_BELOW(tag)) == tag), TAGER,3,6 );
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
            CMMAssert(  ((tag->above == DISCARDED_OFFSET)&&
                        (tag->below == DISCARDED_OFFSET)&&
                        (tag->size == 0)), TAGER,3,7  );
        }

#endif
/*****************************************************************************/

        /*Check block not discarded*/
        if(GET_STATE(tag) == CMM_DISCARDED)
        {
            OSSemPost( p_CMM_event );
            status = MEMORY_DISCARDED;
            break;
        }

        /*Decrement lock count*/
        SET_LOCK_COUNT( tag, (GET_LOCK_COUNT(tag) - 1) );

        /*If lock count is now zero*/
        if(GET_LOCK_COUNT(tag) == 0)
        {
            /*update discard_size array*/
            discard_size[ GET_DISCARD(tag) ] += tag->size;

            /*Set state to CMM_UNLOCKED*/
            SET_STATE(tag, CMM_UNLOCKED);
        }

        /*If debug, collect stats after tag->state changes*/
        #ifdef _DEBUG
        StatCollect(STAT_UNLOCK,tag);
        #endif

        OSSemPost( p_CMM_event );
    }while(FALSE);

    return (status);
}
#ifdef CMI_SAFE_MEM_CHECK
/*******************************************************************************
 *
 *  Function Name : CMIMemorySafeCheck
 *  Description   : This function is called for MemoryTag check.
 *                  If the tag is not present in the currently used tags,
 *                  It identifies and throws a message.
 *                  It also gives the dump of all the currently used tags,
 *                  if CMI_MEM_DUMP defined.
 *  Parameters    : filename - filename of function called from
 *                  line_no  - Line no from where the fn cal initiated
 *                  tag_in   - tag of the CMI
 *                  do_tag_check - boolean value which decides
 *                                  whether to check the tag or not.
 *  Changes       : None
 *  Returns       : STATUS result
 *
 ******************************************************************************/
STATUS CMIMemorySafeCheck(char* filename, ULONG line_no, MEMORY_TAG tag_in, BOOLEAN do_tag_check)
{
    BLOCK_LOG *tag;
    STATUS status = OK;
    UBYTE error, tag_found = FALSE;
#ifdef _DEBUG
    UBYTE header[4] = {41,41,41,41};
    UBYTE footer[4] = {40,40,40,40};
#endif

    if(do_tag_check == FALSE)
    {
        tag_found = TRUE;
    }

    OSSemPend(p_CMM_event, 0, &error);

    tag = first_link;
    tag = TAG_BELOW(tag);

    if((do_tag_check == TRUE) && (tag == tag_in))
    {
        tag_found = TRUE;
    }

    while(tag->below != END_OF_LIST)
    {
#ifdef _DEBUG
        if(tag->ptr != NULL)
        {
            if((memcmp(tag->ptr, (void*)footer, FOOTER_SIZE)) || (memcmp((void*)((UBYTE*)tag->ptr + tag->size - HEADER_SIZE), (void*)header, HEADER_SIZE)))
            {
                MEM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CMIMemorySafeCheck", "Caller <%u, %s>", line_no, filename));
                status = NOT_OK;
            }
        }
#ifdef CMI_MEM_DUMP
        MEM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CMIMemorySafeCheck", "BLOCK_LOG[%x %x %u %u %u %u %u %u] Footer [%02x %02x %02x %02x] Header[%02x %02x %02x %02x]", tag, tag->ptr,
                    tag->size,
                    tag->above,
                    tag->below,
                    tag->discard_lockcount,
                    tag->state_owner,
                    tag->module_owner,
                    (*( (UBYTE*)(tag->ptr) + 0 )),
                    (*( (UBYTE*)(tag->ptr) + 1 )),
                    (*( (UBYTE*)(tag->ptr) + 2 )),
                    (*( (UBYTE*)(tag->ptr) + 3 )),
                    (*( (UBYTE*)(tag->ptr) + tag->size - 1)),
                    (*( (UBYTE*)(tag->ptr) + tag->size - 2)),
                    (*( (UBYTE*)(tag->ptr) + tag->size - 3)),
                    (*( (UBYTE*)(tag->ptr) + tag->size - 4))));
#endif
        if((tag->size > (64 * 1024)) || (tag->module_owner > UNKNOWN_MODULE))
        {
            MEM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CMIMemorySafeCheck", "CMI Error!!! Caller <%u, %s> BLOCK_LOG[%x %u %u %u %u %u %u]", line_no,
                        filename,
                        tag->ptr,
                        tag->size,
                        tag->above,
                        tag->below,
                        tag->discard_lockcount,
                        tag->state_owner,
                        tag->module_owner));
            status = NOT_OK;
        }
#endif
        tag = TAG_BELOW(tag);

        if((do_tag_check == TRUE) && (tag == tag_in))
        {
            tag_found = TRUE;
        }

        if(tag == last_used_link)
        {
            break;
        }

    }
    OSSemPost(p_CMM_event);

    /* Dump the Tag List if the tag is not exist in the list */
    if((do_tag_check == TRUE) && (tag_found == FALSE))
    {
        MEM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CMIMemorySafeCheck", "CMI Error!!! Caller <%u, %s> Unknow tag passed [%x]", line_no, filename, tag_in));

#ifdef CMI_MEM_DUMP
        OSSemPend(p_CMM_event, 0, &error);

        tag = first_link;

        tag = TAG_BELOW(tag);

        while(tag->below != END_OF_LIST)
        {
            if(tag == last_used_link)
            {
                break;
            }
            MEM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CMIMemorySafeCheck", "BLOCK_LOG[%x %x  %u %u %u %u %u %u ] Footer [%02x %02x %02x %02x] Header[%02x %02x %02x %02x]", tag, tag->ptr,
                        tag->size,
                        tag->above,
                        tag->below,
                        tag->discard_lockcount,
                        tag->state_owner,
                        tag->module_owner,
                        (*( (UBYTE*)(tag->ptr) + 0 )),
                        (*( (UBYTE*)(tag->ptr) + 1 )),
                        (*( (UBYTE*)(tag->ptr) + 2 )),
                        (*( (UBYTE*)(tag->ptr) + 3 )),
                        (*( (UBYTE*)(tag->ptr) + tag->size - 1)),
                        (*( (UBYTE*)(tag->ptr) + tag->size - 2)),
                        (*( (UBYTE*)(tag->ptr) + tag->size - 3)),
                        (*( (UBYTE*)(tag->ptr) + tag->size - 4))));
            tag = TAG_BELOW(tag);
        }
        OSSemPost(p_CMM_event);
#endif
    }
    return(status);
}
#endif

