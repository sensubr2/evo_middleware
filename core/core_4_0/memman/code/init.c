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
*  File Name           : Init.c
*  Author              : Nick Howroyd
*  Originated          :
*
*  Description         :Sets up memory area and creates unmovable/undiscardable sentinel
*                      :See Tech Pubs 1134
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.9  $$Author:   vimaladhithank  $$Date:   Apr 20 2007 13:46:22  $
*
******************************************************************************/

/*Global variables*/
#define INCLUDE_MEMMAN_GLOBALS

/* ANSI includes */
#include <assert.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

#ifdef ENABLE_LP64_SUPPORT
#include "stdint.h"
#endif /* ENABLE_LP64_SUPPORT */

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "dbconfig.h"
#include "cmi_cmm.h"
#include "coredbg.h"

/* Intramodule includes */
#include "cmm_int.h"

#include "cmm_stat.h"

UBYTE memory_manager_ram[HEAP_SIZE * 1024];

/*******************************************************************************
 *
 *  Function Name : GetMemMgrRamSize
 *  Description   : Returns the size of memory_manager_ram which needs for 
 *                  caching demux group capabilities
 *
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : size of memory_manager_ram
 *
 ******************************************************************************/
ULONG GetMemMgrRamSize(void)
{
    return( sizeof(memory_manager_ram) );
}

/*******************************************************************************
 *
 *  Function Name : Initialise
 *  Description   : Sets up memory area, linked lists, semophore and global vars
 *
 *  Parameters    : None
 *  Changes       : All globals
 *  Returns       : None
 *
 ******************************************************************************/
void Initialise(void)
{
    BLOCK_LOG *sentinel;
    USHORT align_adjust;

    /*Set up dynamic memory area*/

    /*Initialise*/
    /* the head size is discribed in K */
    total_free_memory = (HEAP_SIZE * 1024);
#ifdef ENABLE_RAM_ANALYSIS
    memset(memory_manager_ram, 0, sizeof(memory_manager_ram));
#endif
    memset(module_memory_usage, 0, (NO_OF_MODULES * sizeof(ULONG)));

    MEM_USAGE_STAT_DBG("ThreadId{Krnl[%lu]ucos[%u]} Time[%lu] IN total_free_memory[0x%X]memory_manager_ram[0x%X]", pthread_self(), OSGetTaskID(), OSTimeGet(),
        total_free_memory, memory_manager_ram );

    /*start of heap */
    p_heap_start = memory_manager_ram;

    /*Maintain heap start for word alignment*/
#ifdef ENABLE_LP64_SUPPORT
	if((uintptr_t)p_heap_start % WORD_MODULUS != 0)
#else
    if((unsigned int)p_heap_start % WORD_MODULUS != 0)
#endif /* ENABLE_LP64_SUPPORT */
    {
#ifdef ENABLE_LP64_SUPPORT
		align_adjust = (WORD_MODULUS - ((uintptr_t)p_heap_start % WORD_MODULUS));
#else
        align_adjust = (WORD_MODULUS - ((unsigned int)p_heap_start % WORD_MODULUS));
#endif /* ENABLE_LP64_SUPPORT */
        total_free_memory -= align_adjust;
        IncrementModuleUsageCount(align_adjust, FindModuleFromTaskId(OSGetTaskID()));
#ifdef ENABLE_LP64_SUPPORT
		p_heap_start += (WORD_MODULUS - ((uintptr_t)p_heap_start % WORD_MODULUS));
#else
        p_heap_start += (WORD_MODULUS - ((unsigned int)p_heap_start % WORD_MODULUS));
#endif /* ENABLE_LP64_SUPPORT */
    }

    /*Maintain heap end for word alignment*/
    p_heap_end = p_heap_start + total_free_memory;

#ifdef ENABLE_LP64_SUPPORT
	if((uintptr_t)p_heap_end % WORD_MODULUS != 0)
#else
    if((unsigned int)p_heap_end % WORD_MODULUS != 0)
#endif /* ENABLE_LP64_SUPPORT */

    {
#ifdef ENABLE_LP64_SUPPORT
		align_adjust = ( (uintptr_t)p_heap_end % WORD_MODULUS );
#else
        align_adjust = ( (unsigned int)p_heap_end % WORD_MODULUS );
#endif /* ENABLE_LP64_SUPPORT */
        total_free_memory -= align_adjust;
        IncrementModuleUsageCount(align_adjust, FindModuleFromTaskId(OSGetTaskID()));
        p_heap_end -= align_adjust;
    }

    /*where next tag to go*/
    p_top_log = (BLOCK_LOG*)p_heap_start;

    /*ptr indicating end of list*/
    end_of_list_ptr = p_top_log - 1;

    /*Set up linked lists*/
    first_link = end_of_list_ptr;
    last_link = end_of_list_ptr;

    /*Create sentinel*/

    /*create new log*/
    sentinel = p_top_log;
    p_top_log += 1;

    /*place in linked list*/
    sentinel->above = END_OF_LIST;
    sentinel->below = END_OF_LIST;
    last_link = sentinel;
    last_used_link = sentinel;
    first_link = sentinel;

    /*set contents  */
    SET_OWNER(sentinel, SENTINEL_ID);
    sentinel->ptr = p_heap_end - 8;
    sentinel->size = 8;
    SET_STATE(sentinel, CMM_LOCKED);
    SET_DISCARD(sentinel, NO_DISCARD);
    total_free_memory -= BLOCK_LOG_SIZE;
    IncrementModuleUsageCount(BLOCK_LOG_SIZE, FindModuleFromTaskId(OSGetTaskID()));
    total_free_memory -= sentinel->size;
    IncrementModuleUsageCount(sentinel->size, FindModuleFromTaskId(OSGetTaskID()));
    strcpy(sentinel->ptr, "SNTNL");

    /*Initialise array 'discard_size' */
    memset(discard_size, 0, (MAX_DISCARD+2)*sizeof(size_t));

    /*Create semaphore of depth 1*/
    p_CMM_event = OSSemCreate(1);

    MEM_DIAG_POST_DEF_PTN_INFO(p_heap_start, total_free_memory);
    MEM_USAGE_STAT_DBG("ThreadId{Krnl[%lu]ucos[%u]} Time[%lu] OUT total_free_memory[0x%X]p_heap_start[0x%X]", pthread_self(), OSGetTaskID(), OSTimeGet(),
        total_free_memory, p_heap_start );
}


/*******************************************************************************
 *
 *  Function Name : GetUnfragSize
 *  Description   : Determines and returns size of unfragmented memory
 *                  NOTE :this is the preferred place for memory allocation
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : Unfrag memory size
 *
 ******************************************************************************/
size_t GetUnfragSize(void)
{
    size_t unfrag_memory;

    /*Check for tag and memory block collision. If fail, linked list or block log(s) corrupt.*/
#ifdef _DEBUG
    CMMAssert( ((BLOCK_LOG*)(last_used_link->ptr) >= p_top_log), TAGER, 2, 1) ;
#endif

    unfrag_memory = (size_t)(last_used_link->ptr) - (size_t)p_top_log;
    return (unfrag_memory);
}


/*******************************************************************************
 *
 *  Function Name : GetHoleSize
 *  Description   : Determines and returns the size of the hole between block
 *                  described by tag; 'above_hole' and the block below it in the heap.
 *  Parameters    : above_hole ( tag of block above hole to be investigated)
 *  Changes       : None
 *  Returns       : returns hole size
 *
 ******************************************************************************/
size_t GetHoleSize( BLOCK_LOG *above_hole )
{
    BLOCK_LOG *below_hole;
    size_t hole_size;

    below_hole = TAG_BELOW(above_hole);

    /*Check memory blocks do not overlap and valid linked list. If fail corrupted linked list or log content*/
#ifdef _DEBUG

    CMMAssert( ( (GET_STATE(above_hole) == CMM_UNLOCKED)||
                 (GET_STATE(above_hole) == CMM_LOCKED)    ),TAGER,2,2 );

    if( above_hole != first_link )
    {
            CMMAssert( ( TAG_BELOW(TAG_ABOVE(above_hole)) == above_hole),TAGER,2,3);
    }
    if( above_hole->below != GET_OFFSET(last_used_link) )
    {
            CMMAssert( ( TAG_ABOVE(TAG_BELOW(above_hole)) == above_hole),TAGER,2,4);
    }
    CMMAssert( ((size_t)(above_hole->ptr) >= ((size_t)(below_hole->ptr) + below_hole->size)), TAGER, 2, 5);

#endif

    hole_size = (size_t)(above_hole->ptr) - ( (size_t)(below_hole->ptr) + below_hole->size ) ;

    return (hole_size);
}


/*******************************************************************************
 *
 *  Function Name : CMITagValid
 *  Description   : This function is called for Memory check.
 *                  Checks tag for NULL, tag range and tag pointer range, if the
 *                  tag is NULL or tag or tag ponter is out of range then it returns
 *                  ERROR
 *  Parameters    : MEMORY_TAG tag      tag of the memory block
 *  Returns       : OK      Memory Check is valid
 *                  ERROR       Memory Check is invalid
 ******************************************************************************/
STATUS CMITagValid(MEMORY_TAG tag)
{
    STATUS status = OK;

    if(tag == NULL)
    {
        CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "CMITagValid", "ERROR: Invalid tag(NULL)"));
        status = ERROR;
    }
    /* safe check added, found while investigating CQ608034 - Astro DMT */
    else if ((((BLOCK_LOG*)(tag)) < first_link) || (((BLOCK_LOG*)(tag)) > p_top_log))
    {
        CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "CMITagValid", "ERROR: Invalid tag(out of block log area <f 0x%X, p_top_log 0x%X, tag 0x%X>)", first_link, p_top_log, ((UBYTE*)(tag))));

        status = ERROR;
    }    
    else if((((UBYTE*)(tag)) < p_heap_start) || (((UBYTE*)(tag)) > p_heap_end))
    {
        CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "CMITagValid", "ERROR: Tag value out of range  p_heap_start 0x%x  p_heap_end 0x%x  tag 0x%x",
                p_heap_start, p_heap_end, ((UBYTE*)((BLOCK_LOG*)(tag)))));

        status = ERROR;
    }
    else if((((BLOCK_LOG*)(tag))->ptr) == NULL)
    {
        CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "CMITagValid", "ERROR: Invalid tag pointer(NULL)"));
        status = ERROR;
    }
    else if((((UBYTE*)(((BLOCK_LOG*)(tag))->ptr)) < p_heap_start) || (((UBYTE*)(((BLOCK_LOG*)(tag))->ptr)) > p_heap_end))
    {
        CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "CMITagValid", "ERROR: Tag pointer value out of range  p_heap_start 0x%x  p_heap_end 0x%x  tag->ptr 0x%x",
            p_heap_start, p_heap_end, ((UBYTE*)(((BLOCK_LOG*)(tag))->ptr))));

        status = ERROR;
    }
    else if ((((((BLOCK_LOG*)(tag))->state_owner) & STATE_MASK) == CMM_NOT_USED))
    {
        CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "CMITagValid", "ERROR: tag 0x%x NOT IN USE", tag));
        status = ERROR;
    }
    return status;
}

#ifdef ENABLE_RAM_ANALYSIS
void HEAP_SIZE_PoolBreakup (void)
{
    MEM_ANALYSIS_LOG(("\n====================HEAP_SIZE==========================\n"));
    MEM_ANALYSIS_LOG(("\n HEAP_SIZE                                :   %d kbytes\n",HEAP_SIZE));
    MEM_ANALYSIS_LOG(("\n MIN_HEAP_SIZE                            :   %d kbytes\n",MIN_HEAP_SIZE));
    MEM_ANALYSIS_LOG(("\n FONTS_SIZE                               :   %d kbytes\n",FONTS_SIZE));
    MEM_ANALYSIS_LOG(("\n TWOFIVESIXPNG_SIZE                       :   %d kbytes\n",TWOFIVESIXPNG_SIZE));
    MEM_ANALYSIS_LOG(("\n OFS_MAX_CACHE_SIZE                       :   %d kbytes\n",OFS_MAX_CACHE_SIZE););
    MEM_ANALYSIS_LOG(("\n EIT_MAX_CMM_MEM_USAGE                    :   %d kbytes\n",EIT_MAX_CMM_MEM_USAGE));
    MEM_ANALYSIS_LOG(("\n (TTXT_MAX_PAGES_TO_CACHE*2)              :   %d kbytes\n",(TTXT_MAX_PAGES_TO_CACHE*2)));
    MEM_ANALYSIS_LOG(("\n SEMS_HEAP                                :   %d kbytes\n",SEMS_HEAP));
    MEM_ANALYSIS_LOG(("\n CRID_HEAP                                :   %d kbytes\n",CRID_HEAP));
    MEM_ANALYSIS_LOG(("\n HEAP_EXTRA                               :   %d kbytes\n",HEAP_EXTRA));
    MEM_ANALYSIS_LOG(("\n TTXT_MAG_HEAP_SIZE                       :   %d kbytes\n",TTXT_MAG_HEAP_SIZE));
    MEM_ANALYSIS_LOG(("\n FFS_READ_CHACHE_SIZE                     :   %d kbytes\n",FFS_READ_CHACHE_SIZE));
    MEM_ANALYSIS_LOG(("\n ON_DATABASE_RW_BUFFER                    :   %d kbytes\n",ON_DATABASE_RW_BUFFER));
    MEM_ANALYSIS_LOG(("\n PLAYER_XML_MEMORY_POOL_SIZE              :   %d kbytes\n",PLAYER_XML_MEMORY_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n NAVIGATOR_INTERNAL_MEM_SIZE              :   %d kbytes\n",NAVIGATOR_INTERNAL_MEM_SIZE));
    MEM_ANALYSIS_LOG(("\n TRANSCODER_PROFILES_MEM_SIZE             :   %d kbytes\n",TRANSCODER_PROFILES_MEM_SIZE));
}
#endif
