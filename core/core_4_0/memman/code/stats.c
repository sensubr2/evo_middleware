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
*  File Name           : stats.c
*  Author              : Nick Howroyd
*  Originated          :
*
*  Description         :Records and outputs stats and significant events.
*                      :See Tech Pubs 1134
*
*  The degree of statistics info collected is determined by 'STAT_DETAIL':
*
*    STAT_DETAIL            Statistics output
*
*     0                       unfrag_memory,    total_free_memory  (available in release)
*     1                     + memory owned by each task
*     2                     + locked memory owned by each task
*     3                     + no of blocks owned by each task
*     4                     + no of locked blocks owned by each task
*     5                     + no of requests made by each task
*     6                     + no of releases made by each task
*     7                     + peak memory used by each task
*     8                     + largest memory allocated by each task
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.11  $$Author:   vimaladhithank  $$Date:   Apr 20 2007 13:46:22  $
*
******************************************************************************/

/* ANSI includes */
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "coretask.h"

/* Intramodule includes */
#include "cmm_int.h"
#include "apixdbg.h"
#include "coredbg.h"
#include "cmm_stat.h"

/*max_string_length to be used by out_string */
#define MAX_STRING_LENGTH    (400)
#define TEMP_LENGTH            (10)

#if (defined _DEBUG) && (STAT_DETAIL != 0)
/*Stats array (debug only)*/
static unsigned int stats_array[NO_OF_TASKS + 1][STAT_DETAIL];
#endif

#ifdef CMI_MEMORY_USAGE_STAT_ENABLE

COMPACT_STAT_DETAILS    statBackgroundCompact[CMM_STAT_MAX_NUM_TASKS_INVOLVED],
                        statCompact[CMM_STAT_MAX_NUM_TASKS_INVOLVED],
                        statMoveBlock[CMM_STAT_MAX_NUM_TASKS_INVOLVED],
                        statShuffleBlock[CMM_STAT_MAX_NUM_TASKS_INVOLVED];

static CMM_STAT_PARTITION_INFO statPartitionInfo;

UBYTE statBackgroundCompactHashKey[NO_OF_TASKS+1];
UBYTE statCompactHashKey[NO_OF_TASKS+1];
UBYTE statMoveBlockHashKey[NO_OF_TASKS+1];
UBYTE statShuffleBlockHashKey[NO_OF_TASKS+1];

#endif /* CMI_MEMORY_USAGE_STAT_ENABLE */

/*Prototype of Windows debug string output function*/
#ifdef _WINDOWS
#define OutputDebugString(x) OutputDebugStringA(x)
extern void __stdcall OutputDebugStringA(const char *lpOutputString);
#endif

/*Use RS232 for debug string output function*/
#ifdef DEBUG_STRINGS_TO_RS232
extern void SendRs232Info(UBYTE *info_string); /*DEBUG ONLY*/
#endif

#if (defined _DEBUG) && (STAT_DETAIL != 0)
/*Local function prototype (debug only)*/
static void CreateStatString(char out_string[], char stat_string[], unsigned int stat_code);
#endif /*(_DEBUG)*/

/*Local function prototype*/
void OutputString(char outstring[]);

/*******************************************************************************
 *
 *  Function Name : StatCollect
 *  Description   : Updates selected statistics. Called from core when
 *                    a Lock, Unlock, Request, Relese or Owner change occurs.
 *  Parameters    : event_code ( id's which fn called)
 *                    tag (describing block concenrned with event)
 *  Changes       : stats_array
 *  Returns       : None
 *
 ******************************************************************************/

#if defined (_DEBUG) && (STAT_DETAIL > 0)
void StatCollect(UBYTE event_code, BLOCK_LOG *tag )
{
    UBYTE calling_task_id;
    UBYTE owner_task_id;

    /*Determine the task owning the memory*/
    owner_task_id = GET_OWNER(tag);

    /* owner_task_id obtained from GET_OWNER is truncated, so retrived from new member */
    GET_OWNER_ID(tag, owner_task_id);

    /*Statistic gathering events*/
    switch(event_code)
    {
        case STAT_REQUEST:

/*no of requests*/
#if STAT_DETAIL >= 5
            stats_array[owner_task_id][4]++;
#endif

/*no of blocks*/
#if STAT_DETAIL >= 3
            stats_array[owner_task_id][2]++;
#endif

/*memory size*/
#if STAT_DETAIL >= 1
            stats_array[owner_task_id][0] += tag->size;
#endif

/*peak memory uasge*/
#if STAT_DETAIL >= 7
            if(stats_array[owner_task_id][0] > stats_array[owner_task_id][6])
            {
                stats_array[owner_task_id][6] = stats_array[owner_task_id][0];
            }
#endif

/*peak memory size requested*/
#if STAT_DETAIL >= 8
            if(tag->size > stats_array[owner_task_id][7])
            {
                stats_array[owner_task_id][7] = tag->size;
            }
#endif

            break;

        case STAT_RELEASE:

/*no of releases*/
#if STAT_DETAIL >= 6
            stats_array[owner_task_id][5]++;
#endif

/*no of locked blocks*/
#if STAT_DETAIL >= 4
            if(GET_STATE(tag) == CMM_LOCKED)
            {
                stats_array[owner_task_id][3]--;
            }
#endif

/*no of blocks*/
#if STAT_DETAIL >= 3
            stats_array[owner_task_id][2]--;
#endif

/*locked memory */
#if STAT_DETAIL >= 2
            if(GET_STATE(tag) == CMM_LOCKED)
            {
                stats_array[owner_task_id][1] -=    tag->size;
            }
#endif

/*memory size*/
#if STAT_DETAIL >= 1
            stats_array[owner_task_id][0] -= tag->size;
#endif
            break;

        case STAT_LOCK:

/*no of locked blocks*/
#if STAT_DETAIL >= 4
            if(GET_STATE(tag) == CMM_UNLOCKED)
            {
                stats_array[owner_task_id][3]++;
            }
#endif

/*locked memory */
#if STAT_DETAIL >= 2
            if(GET_STATE(tag) == CMM_UNLOCKED)
            {
                stats_array[owner_task_id][1] +=    tag->size;
            }
#endif
            break;

        case STAT_UNLOCK:

/*no of locked blocks*/
#if STAT_DETAIL >= 4
            if(GET_STATE(tag) == CMM_UNLOCKED)
            {
                stats_array[owner_task_id][3]--;
            }
#endif

/*locked memory */
#if STAT_DETAIL >= 2
            if(GET_STATE(tag) == CMM_UNLOCKED)
            {
                stats_array[owner_task_id][1] -=    tag->size;
            }
#endif
            break;

        case STAT_OWNER:

        /*Determine which task is calling (this will become memory block owner)*/
        calling_task_id = OSGetTaskID();

/*no of locked blocks*/
#if STAT_DETAIL >= 4
            if(GET_STATE(tag) == CMM_LOCKED)
            {
                stats_array[calling_task_id][3]++;
                stats_array[owner_task_id][3]--;
            }
#endif

/*no of blocks*/
#if STAT_DETAIL >= 3
            stats_array[calling_task_id][2]++;
            stats_array[owner_task_id][2]--;
#endif

/*locked memory */
#if STAT_DETAIL >= 2
            if(GET_STATE(tag) == CMM_LOCKED)
            {
                stats_array[calling_task_id][1] += tag->size;
                stats_array[owner_task_id][1] -= tag->size;
            }
#endif

/*memory size*/
#if STAT_DETAIL >= 1
            stats_array[calling_task_id][0] += tag->size;
            stats_array[owner_task_id][0] -= tag->size;
#endif
            break;

        default:
            /*no such event_code*/
            break;
    }
}

#endif /*(_DEBUG)*/


/*******************************************************************************
 *
 *  Function Name : OutputStats
 *  Description   : Called periodically to output stats info using debug
 *                    string with the following format:
 *                    <tick_count>,<mod_name>,<task_id>,<err_type>,<num_data_fields>,<data1>,..<datan>
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
#ifdef CMM_STATS_OUT_USED

void OutputStats( void )
{
    char out_string[MAX_STRING_LENGTH];
    UBYTE task_id;
    ULONG time;

        /*output; Max size allocation made by each task*/
#if (STAT_DETAIL >= 8)
            CreateStatString(out_string,"TskMaxSz", 8);
            OutputString(out_string);
        /* fall through */
#endif

        /*output; Peak memory usage made by each task*/
#if (STAT_DETAIL >= 7)
            CreateStatString(out_string,"TskPkSz", 7);
            OutputString(out_string);
        /* fall through */
#endif

        /*output; no of releases made by each task*/
#if (STAT_DETAIL >= 6)
            CreateStatString(out_string,"TskRels", 6);
            OutputString(out_string);
        /* fall through */
#endif
        /*output; no of requests made by each task*/
#if (STAT_DETAIL >= 5)
            CreateStatString(out_string, "TskReqs", 5);
            OutputString(out_string);
        /* fall through */
#endif
        /*output; lokced blocks owned by each task*/
#if (STAT_DETAIL >= 4)
            CreateStatString(out_string, "TskBlkLck", 4);
            OutputString(out_string);
        /* fall through */
#endif
        /*output; blocks owned by each task*/
#if (STAT_DETAIL >= 3)
            CreateStatString(out_string, "TskBlk", 3);
            OutputString(out_string);
        /* fall through */
#endif
        /*output; locked memory owned by each task*/
#if (STAT_DETAIL >= 2)
            CreateStatString(out_string, "TskMemLck", 2);
            OutputString(out_string);
        /* fall through */
#endif
        /* output; memory owned by each task*/
#if (STAT_DETAIL >= 1)
            CreateStatString(out_string, "TskMem", 1);
            OutputString(out_string);
        /* fall through */
#endif

#if (STAT_DETAIL >= 0)
        /*Determine calling task and tick count*/
            task_id = OSGetTaskID();
            time = OSTimeGet();

        /*Check returned task_id does not exceed NO_OF_TASKS*/
            assert(task_id < NO_OF_TASKS);

        /* output total memory (also available in release)*/
            sprintf(out_string, "%u,CMM,%u,MemTtl,1,%u\n", (unsigned int)time, (unsigned int)task_id, total_free_memory);
            OutputString(out_string);

        /*output unfrag memory (also available in release)*/
            sprintf(out_string, "%u,CMM,%u,MemUfg,1,%u\n", (unsigned int)time, (unsigned int)task_id, (GetUnfragSize()));
            OutputString(out_string);
#endif

}
#endif /*CMM_STATS_OUT_USED*/

/*******************************************************************************
 *
 *  Function Name : OutputEvent
 *  Description   : Core : Called when a significant event occurs which requires
 *                    a debug string to be output. Has following format:
 *                    <tick_count>,<mod_name>,<task_id>,<event_code>,<num_data_fields>,<data1>,..<datan>
 *  Parameters    : event_code (id's event)
 *                    dataa,
 *                    datab
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void OutputEvent(UBYTE event_code, unsigned int data_a, unsigned int data_b )
{
    char out_string[MAX_STRING_LENGTH];
    USHORT task_id = 0;
    ULONG time_info;

    /*Determine calling task and tick count*/
    task_id = (USHORT)OSGetTaskID();
    time_info = OSTimeGet();

    /*Check returned task_id does not exceed NO_OF_TASKS*/
    assert(task_id < NO_OF_TASKS);


    switch(event_code)
    {
        /*Compaction Starting*/
        case COMPST:
            sprintf(out_string, "%u,CMM,%u,CompSt,1,%u\n", (unsigned int)time_info, (unsigned int)task_id, data_a);
            OutputString(out_string);
            break;

        /*Compaction ends (Request not satisfied))*/
        case COMPENDER:
            sprintf(out_string, "%u,CMM,%u,CompEndEr,1,%u\n", (unsigned int)time_info, (unsigned int)task_id, data_a);
            OutputString(out_string);
            break;

        /*Compaction ends (Request satisfied)*/
        case COMPENDOK:
            sprintf(out_string, "%u,CMM,%u,CompEndOK,1,%u\n", (unsigned int)time_info, (unsigned int)task_id, data_a);
            OutputString(out_string);
            break;

        /*Discarding starts*/
        case DISCST:
            sprintf(out_string, "%u,CMM,%u,DiscSt,2,%u,%u\n", (unsigned int)time_info, (unsigned int)task_id, data_a, data_b);
            OutputString(out_string);
            break;

        /*Discarding ends (Request Satisfied)*/
        case DISCENDOK:
            sprintf(out_string, "%u,CMM,%u,DiscEndOK,2,%u,%u\n", (unsigned int)time_info, (unsigned int)task_id, data_a, data_b);
            OutputString(out_string);
            break;

        /*Discarding ends (Request not satisfied)*/
        case DISCENDER:
            sprintf(out_string, "%u,CMM,%u,DiscEndEr,2,%u,%u\n", (unsigned int)time_info, (unsigned int)task_id, data_a, data_b);
            OutputString(out_string);
            break;

        /*Memory Request Error*/
        case REQER:
            sprintf(out_string, "%u,CMM,%u,ReqEr,2,%u,%u\n", (unsigned int)time_info, (unsigned int)task_id, data_a, data_b);
            OutputString(out_string);
            break;

        /*Bad Tag passed*/
        case TAGER:
            sprintf(out_string, "%u,CMM,%u,TagEr,2,%u,%u\n", (unsigned int)time_info, (unsigned int)task_id, data_a, data_b);
            OutputString(out_string);
            break;

        /*Discard Range Error*/
        case DISCRER:
            sprintf(out_string, "%u,CMM,%u,DiscREr,2,%u,%u\n", (unsigned int)time_info, (unsigned int)task_id, (unsigned int)data_a, data_b);
            OutputString(out_string);
            break;

        /*Overflow Error*/
        case OWNERER:
            sprintf(out_string, "%u,CMM,%u,OwnerEr,2,%u,%u\n", (unsigned int)time_info, (unsigned int)task_id, data_a, data_b);
            OutputString(out_string);
            break;

        /*Overflow Error*/
        case OVFLER:
            sprintf(out_string, "%u,CMM,%u,OvFlEr,2,%u,%u\n", (unsigned int)time_info, (unsigned int)task_id, data_a, data_b);
            OutputString(out_string);
            break;

        /*Underflow Error*/
        case UNFLER:
            sprintf(out_string, "%u,CMM,%u,UnFlEr,2,%u,%u\n", (unsigned int)time_info, (unsigned int)task_id, data_a, data_b);
            OutputString(out_string);
            break;

        /*Lock count range error*/
        case LCRER:
            sprintf(out_string, "%u,CMM,%u,LCREr,2,%u,%u\n", (unsigned int)time_info, (unsigned int)task_id, data_a, data_b);
            OutputString(out_string);
            break;

        /*no such event_code*/
        default:
            break;
    }
}



/*******************************************************************************
 *
 *  Function Name : CreateStatString
 *  Description   : Generates debug string for stats info output.
 *
 *  Parameters    : out_string (debug string),
 *                    stat_string (<event_code> field of string),
 *                    stat_code ( describes which stat to output)
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
#if (defined _DEBUG) && (STAT_DETAIL != 0)
void CreateStatString( char out_string[], char stat_string[], unsigned int stat_code )
{
    char payload_string[MAX_STRING_LENGTH];
    char temp[TEMP_LENGTH];
    unsigned int i;
    unsigned int payload_count;
    UBYTE task_id;
    ULONG time;

    /*create string header*/
    task_id = OSGetTaskID();
    time = OSTimeGet();

    /*Check returned task_id does not exceed NO_OF_TASKS*/
    assert(task_id < NO_OF_TASKS);

    /*Initilase*/
    payload_count = 0;
    strcpy(payload_string, "");

    /*look at all tasks*/
    for(i = 0 ; i<NO_OF_TASKS ;i++ )
    {
        /*only include stats of tasks which are not zero*/
        if(stats_array[i][stat_code-1] != 0)
        {
            /*convert task_id to string and concatenate to payload_string*/
            sprintf(temp, ",%u,", i);
            strcat(payload_string, temp);

            /*convert stat to string and concatenate to payload string*/
            sprintf(temp, "%u", stats_array[i][stat_code-1]);
            strcat(payload_string, temp);

            /*increase payload count by 2 (taskid and stat)*/
            payload_count += 2;
        }
    }

    /*Create string */
    sprintf(out_string, "%u,CMM,%u,%s,%u%s\n", (unsigned int)time, (unsigned int)task_id, stat_string, payload_count, payload_string);
}

#endif /*(_DEBUG)*/


/*******************************************************************************
 *
 *  Function Name : OutputString
 *  Description   : Outputs a debug string (no generic function exists!!)
 *
 *  Parameters    : out_string (debug string),
 *    Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void OutputString(char outstring[])
{
#ifdef _WINDOWS
    OutputDebugStringA(outstring);
#endif

#ifdef DEBUG_STRINGS_TO_RS232
  SendRs232Info((UBYTE*)outstring);
#endif

}

#ifdef ENABLE_MEM_STATS
void Mem_Stats_CMI(void)
{
    printf("Mem_Stats_CMI : GetUnfragSize = 0x%x total_free_memory = 0x%x\n", 
            GetUnfragSize(), total_free_memory);
}
#endif /* ENABLE_MEM_STATS */

/*******************************************************************************
 *
 *  Function Name : CMIMemoryGetStats
 *  Description   : Gets stats
 *
 *  Parameters    : cmm_stats; pointer to destination structure of stats
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CMIMemoryGetStats(CMM_STATS *cmm_stats)
{

#if (defined _DEBUG) && (STAT_DETAIL != 0)
    UBYTE task_id;
#endif

    /*Fill structure content*/

    /*Statistics available to RELEASE*/
    cmm_stats->stat_detail = STAT_DETAIL;

    cmm_stats->unfrag_memory = GetUnfragSize();
    cmm_stats->total_free_memory = total_free_memory;

#if (defined _DEBUG) && (STAT_DETAIL != 0)

    /*Get  task id*/
    task_id = OSGetTaskID();

    /*Statistics available in DEBUG*/
    cmm_stats->task_memory = stats_array[task_id][0];
    cmm_stats->task_locked_memory = stats_array[task_id][1];
    cmm_stats->task_blocks = stats_array[task_id][2];
    cmm_stats->task_locked_blocks = stats_array[task_id][3];
    cmm_stats->task_requests = stats_array[task_id][4];
    cmm_stats->task_releases = stats_array[task_id][5];

#endif

    return (OK);
}


/*******************************************************************************
 *
 *  Function Name : CMMAssert
 *  Description   : if 'state' evaluates to FALSE, outputs debug string and causes
 *                    an assertion, else does nothing.
 *
 *  Parameters    : state : if FALSE, activates assertion.
 *                    event_code : indicates which type of debug string should be output
 *                    data_a : extra data to be output in debug string (if required)
 *                    data_b : extra data to be output in debug string (if required)
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
#ifdef CMM_TRACE_ASSERT
void CMMAssert(BOOLEAN state, UBYTE event_code, unsigned int data_a, unsigned int data_b)
{
    /*if false then serious error occured*/
    if(state == FALSE)
    {
        /*Output event details (if possible) even if OUTPUT_EVENTS_USED not defined*/
        OutputEvent( event_code, data_a, data_b );

        /*force assertion*/
        assert(0);

    }
}
#endif /* CMM_TRACE_ASSERT */

/*******************************************************************************
 *
 *  Function Name : CMIGetLargestFreeMemory
 *  Description   : Gives the largest free memory in the CMM memory
 *
 *  Parameters    : largest_free_memory :size of the largest free memory
 *  Changes       : none
 *  Returns       : OK/ ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS CMIGetLargestFreeMemory(MEMORY_INFO *free_memory_info)
{
    size_t large_free_memory = 0;
    size_t unfrag_memory = 0; 
    BLOCK_LOG *down_list = NULL;
    BLOCK_LOG *below_block = NULL;
    STATUS ret_val = NOT_OK;
    UBYTE error = 0;
    
    if(free_memory_info == NULL)
    {
        ret_val = ILLEGAL_PARAMETER;
    }
    else
    {   
        /*Pend on CMM semophore*/
        OSSemPend(p_CMM_event, 0, &error);
        /*Start from beggining of linked list*/
        down_list = first_link;        
        while(down_list != last_used_link)
        {           
            below_block = TAG_BELOW(down_list);
            if(large_free_memory < ((size_t)(down_list->ptr) - ((size_t)(below_block->ptr) + below_block->size)))
            {
                large_free_memory = (size_t)(down_list->ptr) - ((size_t)(below_block->ptr) + below_block->size);
            }
            down_list = below_block; 
        }        
        unfrag_memory = GetUnfragSize();
        OSSemPost(p_CMM_event);
        
        if(unfrag_memory > large_free_memory)
        {
            large_free_memory = unfrag_memory;
        }
        free_memory_info->largest_free_block = large_free_memory;
        ret_val = OK;
    }
    return ret_val;
}

#ifdef CMI_MEMORY_USAGE_STAT_ENABLE

/*******************************************************************************
*  Function Name : CMIMemoryGetTaskStats
*  Description   : Get the cmm stats of specific task by providing task ID.
*  Parameters    : task_id and cmm_stats to fill the statistics
*  Returns       : STATUS : OK - success, ERROR - failure.
******************************************************************************/
STATUS CMIMemoryGetTaskStats(UBYTE  task_id, CMM_STATS *cmm_stats)
{
    STATUS  status = OK;

    /*Fill structure content*/

    if(NULL != cmm_stats)
    {
        /*Statistics available to RELEASE*/
        cmm_stats->stat_detail = STAT_DETAIL;

        cmm_stats->unfrag_memory = GetUnfragSize();
        cmm_stats->total_free_memory = total_free_memory;

#if STAT_DETAIL >= 1
        cmm_stats->task_memory = stats_array[task_id][0];
#endif

#if STAT_DETAIL >= 2
        cmm_stats->task_locked_memory = stats_array[task_id][1];
#endif

#if STAT_DETAIL >= 3
        cmm_stats->task_blocks = stats_array[task_id][2];
#endif

#if STAT_DETAIL >= 4
        cmm_stats->task_locked_blocks = stats_array[task_id][3];
#endif

#if STAT_DETAIL >= 5
        cmm_stats->task_requests = stats_array[task_id][4];
#endif

#if STAT_DETAIL >= 6
        cmm_stats->task_releases = stats_array[task_id][5];
#endif

#if STAT_DETAIL >= 7
        cmm_stats->task_peak_memory_usage = stats_array[task_id][6];
#endif

#if STAT_DETAIL >= 8
        cmm_stats->task_largest_alloc_size = stats_array[task_id][7];
#endif
    }
    else
    {
        status = ERROR;
    }

    return (status);
}

/*******************************************************************************
*  Function Name : CMIGetStatMemDiagInfo
*  Description   : Get the default partition information.
*  Parameters    : statInfo - default partition info struct to fill.
*  Returns       : void
******************************************************************************/
void CMIGetStatMemDiagInfo(CMM_STAT_PARTITION_INFO *statInfo)
{
    memcpy(statInfo, &statPartitionInfo, sizeof(statPartitionInfo));
}

/*******************************************************************************
*  Function Name : StatMemDiagPostDefaultPatitionInfo
*  Description   : Store the default partition information.
*  Parameters    : base_addr - of default partition, size - size of the partition
*  Returns       : void
******************************************************************************/
void StatMemDiagPostDefaultPatitionInfo(void *base_addr, ULONG size )
{
    statPartitionInfo.ptn_owner_task_id = OSGetTaskID();
    statPartitionInfo.base_addr         = base_addr;
    statPartitionInfo.size              = size;
    statPartitionInfo.create_time       = OSTimeGet();
}

/*******************************************************************************
*  Function Name : StatMemDiagPostCompact
*  Description   : Trace the API Compact() in compact.c
*  Parameters    : is_start: TRUE - in API Entry, FALSE - in API exit
*  Returns       : void
******************************************************************************/
void StatMemDiagPostCompact(BOOLEAN is_start)
{
    ULONG                   curr_time    = OSTimeGet();
    ULONG                   time_diff;
    COMPACT_STAT_DETAILS    *task_detail = &statCompact[GET_INDEX_FROM_HASH_TABLE(statCompactHashKey)];

    if (TRUE == is_start)
    {
        task_detail->owner_task_id = OSGetTaskID();

        task_detail->start_time = curr_time;

        task_detail->num_count_exec++;

        if(0 == task_detail->time_at_first_executed)
        {
            task_detail->time_at_first_executed = curr_time;
        }

        task_detail->time_at_last_executed = curr_time;
    }
    else
    {
        task_detail->end_time = curr_time;

        time_diff = task_detail->end_time - task_detail->start_time;

        if(time_diff > task_detail->max_time_taken_ticks)
        {
            MEM_USAGE_STAT_DBG("ThreadId{Krnl[%lu]ucos[%u]} MaxValueChange Time[%lu] Prev[%u]NewPrev[%u]", pthread_self(), OSGetTaskID(), task_detail->start_time,
                task_detail->max_time_taken_ticks, time_diff);

            task_detail->max_time_taken_ticks = time_diff;

            task_detail->max_time_taken_at = task_detail->start_time;
        }
    }
}

/*******************************************************************************
*  Function Name : StatMemDiagPostBackgroundCompact
*  Description   : Trace the API BackgroundCompact() in compact.c
*  Parameters    : is_start: TRUE - in API Entry, FALSE - in API exit
*  Returns       : void
******************************************************************************/
void StatMemDiagPostBackgroundCompact(BOOLEAN is_start)
{
    ULONG                   curr_time    = OSTimeGet();
    ULONG                   time_diff;
    COMPACT_STAT_DETAILS    *task_detail = &statBackgroundCompact[GET_INDEX_FROM_HASH_TABLE(statBackgroundCompactHashKey)];

    if (TRUE == is_start)
    {
        task_detail->owner_task_id = OSGetTaskID();

        task_detail->start_time = curr_time;

        task_detail->num_count_exec++;

        if(0 == task_detail->time_at_first_executed)
        {
            task_detail->time_at_first_executed = curr_time;
        }

        task_detail->time_at_last_executed = curr_time;
    }
    else
    {
        task_detail->end_time = curr_time;

        time_diff = task_detail->end_time - task_detail->start_time;

        if(time_diff > task_detail->max_time_taken_ticks)
        {
            MEM_USAGE_STAT_DBG("ThreadId{Krnl[%lu]ucos[%u]} MaxValueChange Time[%lu] Prev[%u]NewPrev[%u]", pthread_self(), OSGetTaskID(), task_detail->start_time,
                task_detail->max_time_taken_ticks, time_diff);

            task_detail->max_time_taken_ticks = time_diff;

            task_detail->max_time_taken_at = task_detail->start_time;
        }
    }
}

/*******************************************************************************
*  Function Name : StatMemDiagPostMoveBlock
*  Description   : Trace the API MoveBlock() in compact.c
*  Parameters    : is_start: TRUE - in API Entry, FALSE - in API exit
*  Returns       : void
******************************************************************************/
void StatMemDiagPostMoveBlock(BOOLEAN is_start)
{
    ULONG                   curr_time    = OSTimeGet();
    ULONG                   time_diff;
    COMPACT_STAT_DETAILS    *task_detail = &statMoveBlock[GET_INDEX_FROM_HASH_TABLE(statMoveBlockHashKey)];

    if (TRUE == is_start)
    {
        task_detail->owner_task_id = OSGetTaskID();

        task_detail->start_time = curr_time;

        task_detail->num_count_exec++;

        if(0 == task_detail->time_at_first_executed)
        {
            task_detail->time_at_first_executed = curr_time;
        }

        task_detail->time_at_last_executed = curr_time;
    }
    else
    {
        task_detail->end_time = curr_time;

        time_diff = task_detail->end_time - task_detail->start_time;

        if(time_diff > task_detail->max_time_taken_ticks)
        {
            MEM_USAGE_STAT_DBG("ThreadId{Krnl[%lu]ucos[%u]} MaxValueChange Time[%lu] Prev[%u]NewPrev[%u]", pthread_self(), OSGetTaskID(), task_detail->start_time,
                task_detail->max_time_taken_ticks, time_diff);

            task_detail->max_time_taken_ticks = time_diff;

            task_detail->max_time_taken_at = task_detail->start_time;
        }
    }
}

/*******************************************************************************
*  Function Name : StatMemDiagPostShuffleBlock
*  Description   : Trace the API ShuffleBlock() in compact.c
*  Parameters    : is_start: TRUE - in API Entry, FALSE - in API exit
*  Returns       : void
******************************************************************************/
void StatMemDiagPostShuffleBlock(BOOLEAN is_start)
{
    ULONG                   curr_time    = OSTimeGet();
    ULONG                   time_diff;
    COMPACT_STAT_DETAILS    *task_detail = &statShuffleBlock[GET_INDEX_FROM_HASH_TABLE(statShuffleBlockHashKey)];

    if (TRUE == is_start)
    {
        task_detail->owner_task_id = OSGetTaskID();

        task_detail->start_time = curr_time;

        task_detail->num_count_exec++;

        if(0 == task_detail->time_at_first_executed)
        {
            task_detail->time_at_first_executed = curr_time;
        }

        task_detail->time_at_last_executed = curr_time;
    }
    else
    {
        task_detail->end_time = curr_time;

        time_diff = task_detail->end_time - task_detail->start_time;

        if(time_diff > task_detail->max_time_taken_ticks)
        {
            MEM_USAGE_STAT_DBG("ThreadId{Krnl[%lu]ucos[%u]} MaxValueChange Time[%lu] Prev[%u]NewPrev[%u]", pthread_self(), OSGetTaskID(), task_detail->start_time,
                task_detail->max_time_taken_ticks, time_diff);

            task_detail->max_time_taken_ticks = time_diff;

            task_detail->max_time_taken_at = task_detail->start_time;
        }
    }

}

/*******************************************************************************
*  Function Name : StatMemDiagGetHashValue
*  Description   : Provide a hash value from the hash_table provided.
*  Parameters    : hash_table - hash table base, table_size - max number of hash values.
*  Returns       : hash_value
******************************************************************************/
UBYTE StatMemDiagGetHashValue(UBYTE *hash_table, ULONG table_size)
{
    UBYTE   task_id = OSGetTaskID();
    UBYTE   out_string[MAX_STRING_LENGTH] = {0};

    /* hash_table[0] holds the number of hash value used,
        and when none is used, reset all values of hash_table to 0xFF (invalid) value */
    if(0 == hash_table[0])
    {
        memset(&hash_table[1], 0xFF, (table_size - sizeof(hash_table[0])));
        sprintf(out_string,"StatMemDiagGetHashValue Time:%u, CMM_STAT_MAX_NUM_TASKS_INVOLVED:%u, table_size:%u", OSTimeGet(), CMM_STAT_MAX_NUM_TASKS_INVOLVED, table_size);
        OutputString(out_string);
    }

    /* when hash_table[task_id] is 0xFF,
        then this task is coming for the first time to get the hash value, so allot one */
    if(0xFF == hash_table[task_id])
    {
        hash_table[task_id] = hash_table[0];
        hash_table[0]++;
        MEM_USAGE_STAT_DBG("ThreadId{Krnl[%lu]ucos[%u]} hash_table[%u]:%u", pthread_self(), OSGetTaskID(), task_id, hash_table[task_id]);

        if (CMM_STAT_MAX_NUM_TASKS_INVOLVED < hash_table[0])
        {
            OutputString("\n\nError !!! Max Number of hash value generation is reached, increase CMM_STAT_MAX_NUM_TASKS_INVOLVED value\n\n");
            assert(CMM_STAT_MAX_NUM_TASKS_INVOLVED > hash_table[0]);
        }
    }

    /* At this point, either new slot is allotted or if already allotted, reuse it */
    return hash_table[task_id];
}

#endif /* CMI_MEMORY_USAGE_STAT_ENABLE */

