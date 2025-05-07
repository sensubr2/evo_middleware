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
*  File Name           : request.c
*  Author              : Nick Howroyd
*  Originated          :
*
*  Description         :Reserves a memory block.
*                      :See Tech Pubs 1134
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.10  $$Author:   vimaladhithank  $$Date:   Jul 18 2007 14:52:50  $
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
#include "coretask.h"
#include "coredbg.h"

/* Intramodule includes */
#include "cmm_int.h"
#ifdef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
#include "x37_init.h"
#include "xporting.h"
#endif
#include "cmm_stat.h"

/*Local function prototypes*/
static void UseUnusedLog(BLOCK_LOG *position, BLOCK_LOG **p_tag);
static void NewLog(BLOCK_LOG *position, BLOCK_LOG **p_tag);
static void SetLog(BLOCK_LOG **p_tag, UBYTE* p_point, size_t request_size, UBYTE request_discard);
static void InsertLog(BLOCK_LOG *position, BLOCK_LOG **p_tag);
static void SetModuleOwner(BLOCK_LOG** p_tag, UBYTE task_id);
#ifdef ENABLE_MEMORY_RESTRICTIONS
static BOOLEAN ModuleMemoryLimitReached(MEMORY_MODULE module, ULONG requested_size);
#endif
/*******************************************************************************
 *
 *  Function Name : CMIMemoryRequest
 *  Description   : Core, memory reserve function
 *
 *  Parameters    : *p_tag (pointer to unint tag)
 *                    request_discard
 *                    request_size
 *  Changes       : linked list, discard_size, total_free_memory, *p_top_log
 *  Returns       : STATUS result and *p_tag (initialised tag describing requested block)
 *
 ******************************************************************************/
#ifdef MEMORY_LEAK_ANALYSIS
STATUS CMIMemoryRequest_Debug (MEMORY_TAG *p_tag_in, UBYTE request_discard, size_t request_size, char* file_name, ULONG line_no)
#else
STATUS CMIMemoryRequest(MEMORY_TAG *p_tag_in, UBYTE request_discard, size_t request_size)
#endif
{
    BLOCK_LOG *position;
    STATUS result_status = OK;
    size_t unfrag_memory;
    size_t working_limit;
    UBYTE *p_point;
    UBYTE error;
#ifdef MEMORY_LEAK_ANALYSIS
    char* tmp_file_nm = NULL;
    BOOLEAN slash_found = FALSE;
    SHORT length;
#endif
#ifdef _DEBUG
    UBYTE *ptr_struct;
#endif
    BOOLEAN comp_success;
    BOOLEAN disc_success;
    BLOCK_LOG **p_tag;
#ifdef ENABLE_MEMORY_RESTRICTIONS
    MEMORY_MODULE module;
#endif /* ENABLE_MEMORY_RESTRICTIONS */

    if(request_size == 0)
    {
        CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "CMIMemoryRequest", "ERROR  Requested size is ZERO"));

        result_status = ERROR;
    }
    else if(p_tag_in == NULL)
    {
        CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "CMIMemoryRequest", "ERROR  Invalid TAG(NULL)"));

        result_status = ERROR;
    }
    else
    {
        /*cast void* to BLOCK_LOG* */
        p_tag = (BLOCK_LOG**)p_tag_in;

#ifdef ENABLE_MEMORY_RESTRICTIONS
        module = FindModuleFromTaskId(OSGetTaskID());
        if(FALSE != ModuleMemoryLimitReached(module, request_size))
        {
            result_status = ERROR;
        }
#endif /* ENABLE_MEMORY_RESTRICTIONS */
    /*****************************Debug traps**************************************/
        if(result_status == OK)
        {
#ifdef _DEBUG

            /*Check for valid discard request*/
            CMMAssert((request_discard <= MAX_DISCARD),DISCRER,request_size,request_discard);

            /*If debug, request more memory for header and footer overflow detection*/
            request_size += HEADER_SIZE;
            request_size += FOOTER_SIZE;

#endif /*(_DEBUG)*/
        /****************************************************************************/

            /*Pend CMM semophore*/
            OSSemPend(p_CMM_event, 0, &error);
            assert(error == OS_NO_ERR);

            /*Maintain word alignmemt*/
            if( (request_size % WORD_MODULUS) != 0 )
            {
                request_size += (WORD_MODULUS - (request_size % WORD_MODULUS));
            }

            /*Determine unfragmented memory size*/
            unfrag_memory = GetUnfragSize();

            /*If unfrag_memory is large enough and degree of fragmentation within bounds*/
            /* Use integer arithmetic only !!! */
            working_limit = (total_free_memory*FRAGMENTATION_THRESHOLD)/10;
            if( (unfrag_memory >= (request_size + BLOCK_LOG_SIZE) )&&
                (unfrag_memory > working_limit) )
            {
                /*Get Bottom Pointer*/
                p_point = (last_used_link->ptr);

                /*Place request in unfrag memory (fast request route)*/
                p_point -= request_size;
                InsertLog(last_used_link, p_tag);
                SetLog(p_tag, p_point, request_size, request_discard);
            }
            else
            /*Compact and discard until request possible*/
            {
                /*If total free memory is not large enough to satisfy request*/
                if( total_free_memory <= (request_size + BLOCK_LOG_SIZE) )
                {
                    /*Start discarding*/
                    disc_success = Discard(request_size, request_discard);

                    /*If couldn't even find enough memory of low enough priority to discard*/
                    if(disc_success == FALSE)
                    {
                        OSSemPost(p_CMM_event);

                        /*Output event debug string*/
                        OutputEvent(REQER, request_size, request_discard);

                        *p_tag = NULL;
                        result_status = ERROR;

                    }
                }

                if(result_status == OK)
                {
                    /*Enough total free memory exists but this memory is fragmented,
                     hence compact and discard until large enough hole found*/
                    do
                    {
                        /*Begin compacting*/
                        comp_success = Compact(request_size, &position);

                        /*If compaction fails to find large enough hole*/
                        if(comp_success == FALSE)
                        {
                            /*Start discarding*/
                            disc_success = Discard(request_size, request_discard);

                            /*If couldn't even find enough memory of low enough priority to discard*/
                            if(disc_success == FALSE)
                            {
                                OSSemPost(p_CMM_event);

                                /*Output event debug string if possible*/
                                OutputEvent(REQER, request_size, request_discard);

                                *p_tag = NULL;
                                result_status = ERROR;
                                break;
                            }
                        }
                    }
                    while( comp_success == FALSE );

                    if(result_status == OK)
                    {
                        /*Place request in found hole*/
                        p_point = position->ptr;
                        p_point -= request_size;
                        InsertLog(position, p_tag);
                        SetLog(p_tag, p_point, request_size, request_discard);
                        result_status = OK;
                    }
                }
            }

            if(result_status == OK)
            {
                /*If debug set header and footer and update stats*/
#ifdef _DEBUG

                /*Check log given is correct (if fail then internal CMM lists corrupt!!)*/
                CMMAssert( (TAG_BELOW(TAG_ABOVE(*p_tag)) == (*p_tag)),TAGER,7,1);
                if( (*p_tag)->below != END_OF_LIST )
                {
                    CMMAssert( (TAG_ABOVE(TAG_BELOW(*p_tag)) == (*p_tag)),TAGER,7,2);
                }

                /*Get pointer to bottom of footer*/
                ptr_struct = (*p_tag)->ptr;

                /*Memoryset footer*/
                memset(ptr_struct, FOOTER_SET, FOOTER_SIZE);

                /*Initialise block contents*/
                memset((ptr_struct + FOOTER_SIZE), INIT_SET, (request_size - HEADER_SIZE - FOOTER_SIZE) );

                /*Memoryset header*/
                memset((ptr_struct + request_size - HEADER_SIZE), HEADER_SET, HEADER_SIZE);

                /*Update stats*/
                StatCollect(STAT_REQUEST, *p_tag);

#endif

                OSSemPost(p_CMM_event);

                result_status = CMITagValid(*p_tag);
            }
#ifdef MEMORY_LEAK_ANALYSIS

           tmp_file_nm = (char*)(file_name);
           for(length = (SHORT)strlen (file_name); length>=0 ; length--)
           {
               /*Pick the file name after '/'; as in some cases we get filename with the path*/
               /*for example we get "draw.c" as "graphics/lagacy/code"*/
               if(file_name[length] == '\\' || file_name[length] == '/')
               {
                   slash_found = TRUE;
                   break;
               }
           }

           if(TRUE == slash_found)
           {
               tmp_file_nm = (char*)(file_name + length + 1);
           }

           /*if file name is having less then (FILE_NAME_LENGTH-1) characters*/
           length = (strlen(tmp_file_nm) < FILE_NAME_LENGTH) ? ((SHORT)strlen(tmp_file_nm)) : (SHORT)(FILE_NAME_LENGTH - 1) ;

           memcpy(((*p_tag)->file_name),tmp_file_nm,(USHORT)length);
           (*p_tag)->file_name[length]='\0';

           (*p_tag)->line_no = (USHORT)line_no;
           ((*p_tag)->time_stamp) = OSTimeGet();
#endif
        }
    }

    MEM_USAGE_STAT_DBG_DEF_PTN("ThreadId{Krnl[%lu]ucos[%u]} Time[%lu] IN p_tag_in[0x%X]*p_tag_in[0x%X]request_discard[0x%X]request_size[0x%X]result_status[0x%X]",
        pthread_self(), OSGetTaskID(), OSTimeGet(), p_tag_in, *p_tag_in, request_discard, request_size, result_status);

    return result_status;
}

#ifdef ENABLE_MEMORY_RESTRICTIONS
/*******************************************************************************
 *
 *  Function Name : ModuleMemoryLimitReached
 *  Description   : Checks if the memory usage of the module has crossed
 *                    its limits
 *
 *  Parameters    : module - of which the limit has to be checked
 *                    requested_size - size of memory to be allocated to that module
 *  Changes       : None
 *  Returns       : BOOLEAN limit_reached
 *
 ******************************************************************************/
static BOOLEAN ModuleMemoryLimitReached(MEMORY_MODULE module, ULONG requested_size)
{
    ULONG memory_used = 0;
    BOOLEAN limit_reached = FALSE;
    if(module != UNKNOWN_MODULE)
    {

        switch(module)
        {
            case APP_AND_ENG_MODULE:
            case OFS_DSMCC_MODULE:
                memory_used = GetModuleMemoryUsage(APP_AND_ENG_MODULE) + GetModuleMemoryUsage(OFS_DSMCC_MODULE) + requested_size;
                if (memory_used > (OFS_MAX_CACHE_SIZE * 1024))
                {
                    limit_reached = TRUE;
                }
                break;
            case EIT_MODULE:
                memory_used = GetModuleMemoryUsage(module);
                memory_used += requested_size; /*To check if the combined total will cross the limit*/
                if (memory_used > EIT_MAX_CMM_MEM_BYTES)
                {
                    limit_reached = TRUE;
                }
                break;
            case UNKNOWN_MODULE:
                memory_used = GetModuleMemoryUsage(module);
                memory_used += requested_size; /*To check if the combined total will cross the limit*/
                if (memory_used > (((HEAP_SIZE - (OFS_MAX_CACHE_SIZE + EIT_MAX_CMM_MEM_USAGE))*1024)))
                {
                    limit_reached = TRUE;
                }
                break;
            default:
                break;
        }
    }
    return limit_reached;
}
#endif

/*******************************************************************************
 *
 *  Function Name : InsertLog
 *  Description   : Creates a log indicating state, size, discard level,
 *                    present position etc of requested memory block
 *
 *  Parameters    : *p_tag (uninit tag )
 *                    position (tag of block above insertion point)
 *  Changes       : linked list, discard_size, total_free_memory, *p_top_log
 *  Returns       : None
 *
 ******************************************************************************/
void InsertLog(BLOCK_LOG *position, BLOCK_LOG **p_tag)
{
    /*If unused log exists, now use it */
    if(last_used_link != last_link)
    {
        UseUnusedLog( position, p_tag );
    }
    else
    {
    /*Create new log (no unused logs exist)*/
        NewLog( position, p_tag );
    }
}

/*******************************************************************************
 *
 *  Function Name :UseUnusedLog
 *  Description   :Re-Uses the log of a block which has been released.
 *
 *  Parameters    : *p_tag (uninit tag )
 *                    position (tag of block above insertion point)
 *  Changes       : linked list
 *  Returns       : None
 *
 ******************************************************************************/
void UseUnusedLog( BLOCK_LOG *position, BLOCK_LOG **p_tag )
{
    BLOCK_LOG *below_position;
    BLOCK_LOG *above_unused;
    BLOCK_LOG *below_unused;

    /* If insertion position is at end of linked list*/
    if( position == last_used_link )
    {
        /*Tag of unused log*/
        *p_tag = TAG_BELOW(last_used_link);

        /*The unused log is now last_used_link*/
        last_used_link = *p_tag;
    }
    else
    /*Place in linked list at insertion point*/
    {
        /*Tag of log above unused log*/
        above_unused = last_used_link;

        /*Tag of unused log*/
        *p_tag = TAG_BELOW(last_used_link);

        /*Tag of log below unused log (maybe NULL)*/
        below_unused = TAG_BELOW(*p_tag);

        /*Remove unused log from linked list*/
        above_unused->below = GET_OFFSET(below_unused);
        if( below_unused == end_of_list_ptr )
        {
            last_link = above_unused;
        }
        else
        {
            below_unused->above = GET_OFFSET(above_unused);
        }

        /*Place unused log in new position*/
        below_position = TAG_BELOW(position);
        (*p_tag)->above = GET_OFFSET(position);
        (*p_tag)->below = GET_OFFSET(below_position);
        position->below = GET_OFFSET((*p_tag));
        below_position->above = GET_OFFSET((*p_tag));
    }
}

/*******************************************************************************
 *
 *  Function Name : NewLog
 *  Description   : No unsed logs exist so new log will be created above the
 *                    top log in the heap
 *  Parameters    : *p_tag (uninit tag )
 *                    position (tag of block above insertion point)
 *  Changes       : linked list
 *  Returns       : None
 *
 ******************************************************************************/
void  NewLog(BLOCK_LOG *position, BLOCK_LOG **p_tag )
{
    BLOCK_LOG *below_position;

    /*Create new log*/
    (*p_tag) = p_top_log;
    p_top_log += 1;
    total_free_memory -= BLOCK_LOG_SIZE;
    IncrementModuleUsageCount(BLOCK_LOG_SIZE, FindModuleFromTaskId(OSGetTaskID()));

    /*If new position is at end of linked list*/
    if( position == last_used_link )
    {
        /*Previous last link points to this the new last link*/
        last_link->below = GET_OFFSET(*p_tag);

        /* This the new last link points to previous last link */
        (*p_tag)->above = GET_OFFSET(last_link);

        /* No blocks below    */
        (*p_tag)->below = END_OF_LIST;

        /* This log now last link*/
        last_link = (*p_tag);

        /* This log also now last_used_log*/
        last_used_link = (*p_tag);
    }
    else
    /*New log to be inserted below 'position' in linked list*/
    {
        /*Tag of log below insertion point*/
        below_position = TAG_BELOW(position);

        /*get new log's pointers */
        (*p_tag)->above = GET_OFFSET(position);

        /*Update logs above and below insertion point */
        (*p_tag)->below = GET_OFFSET(below_position);
        position->below = GET_OFFSET((*p_tag));
        below_position->above = GET_OFFSET((*p_tag));
    }
}

/*******************************************************************************
 *
 *  Function Name : IncrementModuleUsageCount
 *  Description   : Increments the memory usage of particular module
 *
 *  Parameters    : size - size to be incremented
 *                    task_id - Task ID of requesting task
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void IncrementModuleUsageCount(ULONG size, MEMORY_MODULE module)
{
    module_memory_usage[module] += size;
}

/*******************************************************************************
 *
 *  Function Name : GetModuleMemoryUsage
 *  Description   : Returns size of memory used by requested module
 *
 *  Parameters    : module - module for which memory usage needs to be calculated
 *
 *  Changes       : None
 *  Returns       : size of memory used by requested module
 *
 ******************************************************************************/
ULONG GetModuleMemoryUsage(MEMORY_MODULE module)
{
    ULONG ret_size = 0;
    if(module >= APP_AND_ENG_MODULE || module <= UNKNOWN_MODULE)
    {
        ret_size = module_memory_usage[module];

    }
    return ret_size;
}

/*******************************************************************************
 *
 *  Function Name : GetModuleFreeMemory
 *  Description   : Returns size of memory that can be still allocated for the module
 *
 *  Parameters    : module - module for which memory usage needs to be calculated
 *
 *  Changes       : None
 *  Returns       : size of memory that can be still allocated for the module
 *
 ******************************************************************************/
ULONG GetModuleFreeMemory(MEMORY_MODULE module)
{
    ULONG free_memory = 0;
    ULONG memory_used;
    switch(module)
    {
        case APP_AND_ENG_MODULE:
        case OFS_DSMCC_MODULE:
            memory_used = GetModuleMemoryUsage(APP_AND_ENG_MODULE) + GetModuleMemoryUsage(OFS_DSMCC_MODULE);
            free_memory = (OFS_MAX_CACHE_SIZE * 1024) - memory_used;
            break;

        case EIT_MODULE:
            memory_used = GetModuleMemoryUsage(module);
            free_memory = EIT_MAX_CMM_MEM_BYTES - memory_used;
            break;

        case UNKNOWN_MODULE:
            memory_used = GetModuleMemoryUsage(module);
            free_memory  = ((HEAP_SIZE - (OFS_MAX_CACHE_SIZE + EIT_MAX_CMM_MEM_USAGE))*1024) - memory_used;
            break;

        default:
            break;
    }
    return free_memory;
}

/*******************************************************************************
 *
 *  Function Name : GetMemBlockHdrSize
 *  Description   : This function shall return the size of BLOCK_LOG structure.
 *
 *  Parameters    : None
 *
 *  Changes       : None
 *  Returns       : size of CMM Memory block header size.
 *
 ******************************************************************************/
ULONG GetMemBlockHdrSize(void)
{ /* CQ983184 */
    return ((ULONG)(BLOCK_LOG_SIZE));
}

/*******************************************************************************
 *
 *  Function Name : FindModuleFromTaskId
 *  Description   : Finds which module the task belongs to from CMMs
 *                     point of view
 *
 *  Parameters    : task_id
 *
 *  Changes       : None
 *  Returns       : module id
 *
 ******************************************************************************/
MEMORY_MODULE FindModuleFromTaskId(UBYTE task_id)
{
    MEMORY_MODULE module;
    switch(task_id)
    {
        case IENGINE_PRIORITY:
        case APP_PRIORITY:
            module = APP_AND_ENG_MODULE;
            break;
        case OFS_PRIORITY:
#ifdef DSMCC_USED
        case DSM_PRIORITY:
#endif /* DSMCC_USED */
#ifdef HTTPC_USED
        case HTT_PRIORITY:
#endif /* HTTPC_USED */
            module = OFS_DSMCC_MODULE;
            break;
        case DBM_PRIORITY:
        case HUFF_PRIORITY:
#ifdef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
	 	case XINIT_BG_TASK_PRIORITY:
#endif
            module = EIT_MODULE;
            break;
        default:
            module = UNKNOWN_MODULE;
            break;
    }
    return module;
}

/*******************************************************************************
 *
 *  Function Name : SetModuleOwner
 *  Description   : Sets module owner
 *
 *  Parameters    : *p_tag ( tag of owner to be set)
 *
 *  Changes       : module_owner of tag
 *  Returns       : None
 *
 ******************************************************************************/
static void SetModuleOwner(BLOCK_LOG** p_tag, UBYTE task_id)
{
    MEMORY_MODULE module;
    module = FindModuleFromTaskId(task_id);
    (*p_tag)->module_owner = module;
}

/*******************************************************************************
 *
 *  Function Name : SetLog
 *  Description   : Sets contents of the Log and updates global variables
 *
 *  Parameters    : *p_tag ( tag of log to be set)
 *                    p_point( pointer)
 *                    request_size,
 *                    UBYTE request_discard
 *  Changes       : tag's log content, toal_memory, discard_size
 *  Returns       : None
 *
 ******************************************************************************/
void SetLog( BLOCK_LOG **p_tag, UBYTE* p_point, size_t request_size, UBYTE request_discard)
{
    /*Set log contents*/
    UBYTE task_id;
    task_id = OSGetTaskID();
    SET_OWNER(*p_tag, task_id);
    (*p_tag)->ptr = p_point;
    (*p_tag)->size = request_size;
    SET_STATE(*p_tag, CMM_UNLOCKED);
    SET_LOCK_COUNT(*p_tag, 0);
    SET_DISCARD(*p_tag, request_discard);
    SetModuleOwner(p_tag, task_id);
    /*Update globals*/
    discard_size[request_discard] += request_size;
    total_free_memory -= request_size;
    IncrementModuleUsageCount(request_size, FindModuleFromTaskId(task_id));
}

/*******************************************************************************
 *
 *  Function Name : CMIMemoryLeakCheck
 *  Description   : It gives the dump of all the currently used tags
 *
 *  Parameters    : chk_before_time_stamp : timestamp(this func wil dump all
                    info about the tags having time stamp older than this)
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
#ifdef MEMORY_LEAK_ANALYSIS
void CMIMemoryTagLogs(ULONG chk_before_time_stamp)
{

    BLOCK_LOG *tag;
    ULONG time_stmp;

    time_stmp = OSTimeGet();

    CoreDebug(" ________________________MEMORY LEAK ANALYSYS LOGS________________________ ");
    CoreDebug(" Total Free CMM Memory %u , Unfragmented CMM memory %u  ",(ULONG)total_free_memory,(ULONG)GetUnfragSize());
    CoreDebug(" >>>>>>>>>>>>> dump of all the Active tags at time_stmp = %u <<<<<<<<<<<<< \n",time_stmp);

    CoreDebug(" --------------------------------------------------------------------------");
    CoreDebug(" |  %12s  %12s  %12s  %12s  %12s  | ","TAG","SIZE(BYTES)","FILE NAME","LINE NUMBER","TIME STAMP");
    CoreDebug(" --------------------------------------------------------------------------");

            tag = first_link;
            tag = TAG_BELOW(tag);

            while(tag->below != END_OF_LIST)
            {
                /*if chk_before_time_stamp is zero, it will dump all the active memory tag info
                else info about the tags having time stamp older than chk_before_time_stamp*/

                if((chk_before_time_stamp == 0)||(tag->time_stamp < chk_before_time_stamp))
                {
                    if(GET_STATE(tag) != CMM_NOT_USED)
                    {
                    CoreDebug(" |  %12x  %12u  %12s  %12u  %12u  | ",
                            tag,
                            tag->size,
                            tag->file_name,
                            tag->line_no,
                            tag->time_stamp);
                    }
                }
                tag = TAG_BELOW(tag);
            }

    CoreDebug(" --------------------------------------------------------------------------");
}
#endif

