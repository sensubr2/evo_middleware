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
*  File Name           : MStats.c
*  Author              : LokeshB
*  Originated          :
*
*  Description         : Records and outputs stats and significant events.
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   lokeshb  $$Date:   Mar 22 2007 18:25:30  $
*
******************************************************************************/

/*******************************************************************************
 *  The degree of statistics info collected is determined by 'STAT_DETAIL':
 *	
 *	STAT_DETAIL			Statistics output						
 *
 *	 0					   unfrag_memory,	total_free_memory  (available in release)
 *	 1					 + memory owned by each task
 *	 2					 + locked memory owned by each task		
 *	 3					 + no of blocks owned by each task 
 *	 4					 + no of locked blocks owned by each task 
 *	 5					 + no of requests made by each task 
 *	 6					 + no of releases made by each task 
 *    7           		 + peak memory used by each task
 *
 ******************************************************************************/

#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "type.h"
#include "ucos.h"

#include "cmm_int.h"
#include "cmi_cmm.h"
#include "coretask.h"
#include "cmm_part.h"

#include "apixdbg.h"
#include "coredbg.h"
#include "cmm_stat.h"

/*max_string_length to be used by out_string */
#define MAX_STRING_LENGTH	(400)	
#define TEMP_LENGTH			(10)

#if (defined _DEBUG) && (STAT_DETAIL != 0)
/*Stats array (debug only)*/
static unsigned int stats_array[NO_OF_TASKS + 1][STAT_DETAIL]; 
#endif

#ifdef CMI_MEMORY_USAGE_STAT_ENABLE
COMPACT_STAT_DETAILS statBackgroundCompactInPartition[CMM_STAT_MAX_NUM_TASKS_INVOLVED],
                            statCompactInPartition[CMM_STAT_MAX_NUM_TASKS_INVOLVED],
                            statMoveBlockInPartition[CMM_STAT_MAX_NUM_TASKS_INVOLVED],
                            statShuffleBlockInPartition[CMM_STAT_MAX_NUM_TASKS_INVOLVED];
CMM_STAT_PARTITION_INFO statInPartitionInfo[CMM_STAT_MAX_NUM_TASKS_INVOLVED];

UBYTE statBackgroundCompactInPartitionHashKey[NO_OF_TASKS+1];
UBYTE statCompactInPartitionHashKey[NO_OF_TASKS+1];
UBYTE statMoveBlockInPartitionHashKey[NO_OF_TASKS+1];
UBYTE statShuffleBlockInPartitionHashKey[NO_OF_TASKS+1];
UBYTE statInPartitionInfoHashKey[NO_OF_TASKS+1];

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
 *  Function Name : StatCollectInPartition
 *  Description   : Updates selected statistics. Called from core when  
 *					a Lock, Unlock, Request, release or Owner change occurs.
 *  Parameters    : in_p_tag (partition tag)
 * 					event_code ( id's which function called)
 *					tag (describing block concerned with event)          
 *  Returns       : None
 *    
 ******************************************************************************/

#if defined (_DEBUG) && (STAT_DETAIL > 0)
void StatCollectInPartition(PARTITION_TAG *in_p_tag, UBYTE event_code, BLOCK_LOG *tag )
{
	PARTITION_BLOCK *p_head;
	UBYTE calling_task_id;
	UBYTE owner_task_id;

	p_head = (PARTITION_BLOCK *)in_p_tag;
	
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
				stats_array[owner_task_id][1] -=	tag->size;	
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
				stats_array[owner_task_id][1] +=	tag->size;	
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
				stats_array[owner_task_id][1] -=	tag->size;	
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
 *  Function Name : OutputStatsInPartition
 *  Description   : Called periodically to output stats info using debug 
 *					string with the following format:
 *					<tick_count>,<mod_name>,<task_id>,<err_type>,<num_data_fields>,<data1>,..<datan>
 *  Parameters    : in_p_tag (describing partition tag)
 *  Returns       : None
 *    
 ******************************************************************************/		
#ifdef CMM_STATS_OUT_USED

void OutputStatsInPartition(PARTITION_TAG *in_p_tag)
{
	PARTITION_BLOCK *p_head;
	char out_string[MAX_STRING_LENGTH];
	UBYTE task_id;
	ULONG time;

	p_head = (PARTITION_BLOCK *)in_p_tag;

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
			sprintf(out_string, "%u,CMM,%u,MemTtl,1,%u\n", (unsigned int)time, (unsigned int)task_id, p_head->total_free_space);
			OutputString(out_string);
		
		/*output unfrag memory (also available in release)*/
			sprintf(out_string, "%u,CMM,%u,MemUfg,1,%u\n", (unsigned int)time, (unsigned int)task_id, (GetUnfragSize()));
			OutputString(out_string);
#endif			
		
}		
#endif /*CMM_STATS_OUT_USED*/
 


/*******************************************************************************
 *
 *  Function Name : CreateStatString
 *  Description   : Generates debug string for stats info output.
 *					
 *  Parameters    : out_string (debug string),
 *					stat_string (<event_code> field of string), 
 *					stat_code ( describes which stat to output)           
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
 *  Function Name : CMIMemoryGetStatsInPartition
 *  Description   : Gets stats 
 *  Parameters    : in_p_tag (partition tag)
 *					cmm_stats; pointer to destination structure of stats         
 *  Returns       : STATUS 
 *    
 ******************************************************************************/
STATUS CMIMemoryGetStatsInPartition(PARTITION_TAG *in_p_tag, CMM_STATS *cmm_stats)
{
	PARTITION_BLOCK *p_head;
#if (defined _DEBUG) && (STAT_DETAIL != 0)
	UBYTE task_id;
#endif

	p_head = (PARTITION_BLOCK *) in_p_tag;
	/*Fill structure content*/

	/*Statistics available to RELEASE*/
	cmm_stats->stat_detail = STAT_DETAIL;
	cmm_stats->unfrag_memory = GetUnfragSizeInPartition(in_p_tag);
	cmm_stats->total_free_memory = p_head->total_free_space;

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
 *  Function Name	: CMIGetLargestFreeMemoryInPartition
 *  Description		: Gives the largest free memory in the CMM partition 
 *  Parameters    	: p_tag: partition tag
 *			    	  largest_free_memory: size of the largest free memory in the partition
 *  Changes       	: None
 *  Returns       	: OK/ NOT_OK
 *
 ******************************************************************************/
STATUS CMIGetLargestFreeMemoryInPartition(PARTITION_TAG in_p_tag, MEMORY_INFO *free_memory_info)
{
    size_t large_free_memory = 0;
    size_t unfrag_memory = 0;  
    BLOCK_LOG *below_block = NULL;    
    PARTITION_BLOCK *p_head = NULL;
    BLOCK_LOG *p_down_list = NULL;
    STATUS ret_val = NOT_OK;
    UBYTE error = 0;

     if((in_p_tag == NULL) || (free_memory_info == NULL))
     {
        ret_val = ILLEGAL_PARAMETER;
     }
     else
     {
        p_head = (PARTITION_BLOCK *) in_p_tag;
        
        /*prevent change in globals and block logs while cycling linked list, moving blocks etc*/
        OSSemPend(p_head->p_CMM_event, 0, &error);
        p_down_list = p_head->first_link;    
        while(p_down_list != (p_head->last_used_link))
        {       
            below_block = TAG_BELOW_IN_PARTITION(p_head, p_down_list);
            if(large_free_memory < ((size_t)(p_down_list->ptr) - ((size_t)(below_block->ptr) + below_block->size)))
            {
                large_free_memory = ((size_t)(p_down_list->ptr) - ((size_t)(below_block->ptr) + below_block->size));
            }
            p_down_list = below_block;
        }
        unfrag_memory = GetUnfragSizeInPartition(in_p_tag);
        OSSemPost(p_head->p_CMM_event);
        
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
*  Function Name : CMIMemoryGetTaskStatsInPartition
*  Description   : Get the cmm stats of specific task by providing task ID.
*  Parameters    : task_id and cmm_stats to fill the statistics, in_p_tag - for unfrag, total free mem size.
*  Returns       : STATUS : OK - success, ERROR - failure.
******************************************************************************/
STATUS CMIMemoryGetTaskStatsInPartition(UBYTE task_id, PARTITION_TAG *in_p_tag, CMM_STATS *cmm_stats)
{
    STATUS  status = OK;
    PARTITION_BLOCK *p_head;

    if (NULL != cmm_stats)
    {
        p_head = (PARTITION_BLOCK *) in_p_tag;
        /*Fill structure content*/

        /*Statistics available to RELEASE*/
        cmm_stats->stat_detail = STAT_DETAIL;

        if(NULL != in_p_tag)
        {
            cmm_stats->unfrag_memory = GetUnfragSizeInPartition(in_p_tag);
            cmm_stats->total_free_memory = p_head->total_free_space;
        }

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
*  Function Name : CMIGetStatMemDiagInPartitionInfo
*  Description   : Get the partition information like base_addr, size, tag, etc.
*  Parameters    : task_id, statInfo - partition info struct to fill.
*  Returns       : void
******************************************************************************/
void CMIGetStatMemDiagInPartitionInfo(ULONG task_id, CMM_STAT_PARTITION_INFO *statInfo)
{
    UBYTE   index;

    for(index=0; index < GET_NUM_ALLOTTED_HASH_VALUES(statInPartitionInfoHashKey); ++index)
    {
        if(task_id == statInPartitionInfo[index].ptn_owner_task_id)
        {
            memcpy(statInfo, &statInPartitionInfo[index], sizeof(CMM_STAT_PARTITION_INFO));
            break;
        }
    }
}

/*******************************************************************************
*  Function Name : StatMemDiagPostUserPatitionInfo
*  Description   : Store the user partition information.
*  Parameters    : base_addr, size and tag - of user partition.
*  Returns       : void
******************************************************************************/
void StatMemDiagPostUserPatitionInfo(void *base_addr, ULONG size, void *tag )
{
    CMM_STAT_PARTITION_INFO *stat_info = NULL;
    ULONG       index = GET_INDEX_FROM_HASH_TABLE(statInPartitionInfoHashKey);

    statInPartitionInfo[index].ptn_owner_task_id = OSGetTaskID();
    statInPartitionInfo[index].base_addr         = base_addr;
    statInPartitionInfo[index].size              = size;
    statInPartitionInfo[index].tag               = tag;
    statInPartitionInfo[index].create_time       = OSTimeGet();
    MEM_USAGE_STAT_DBG("ThreadId{Krnl[%lu]ucos[%u]} index[%u]ptn_owner_task_id[%u]", pthread_self(), OSGetTaskID(), index,
        statInPartitionInfo[index].ptn_owner_task_id);
}

/*******************************************************************************
*  Function Name : StatMemDiagPostCompactInPartition
*  Description   : Trace the API CompactInPartition() in mcompact.c
*  Parameters    : is_start: TRUE - in API Entry, FALSE - in API exit
*  Returns       : void
******************************************************************************/
void StatMemDiagPostCompactInPartition(BOOLEAN is_start)
{
    ULONG                   curr_time    = OSTimeGet();
    ULONG                   time_diff;
    COMPACT_STAT_DETAILS    *task_detail = &statCompactInPartition[GET_INDEX_FROM_HASH_TABLE(statCompactInPartitionHashKey)];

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
*  Function Name : StatMemDiagPostBackgroundCompactInPartition
*  Description   : Trace the API BackgroundCompactInPartition() in mcompact.c
*  Parameters    : is_start: TRUE - in API Entry, FALSE - in API exit
*  Returns       : void
******************************************************************************/
void StatMemDiagPostBackgroundCompactInPartition(BOOLEAN is_start)
{
    ULONG                   curr_time    = OSTimeGet();
    ULONG                   time_diff;
    COMPACT_STAT_DETAILS    *task_detail = &statBackgroundCompactInPartition[GET_INDEX_FROM_HASH_TABLE(statBackgroundCompactInPartitionHashKey)];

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
*  Function Name : StatMemDiagPostMoveBlockInPartition
*  Description   : Trace the API MoveBlockInPartition() in mcompact.c
*  Parameters    : is_start: TRUE - in API Entry, FALSE - in API exit
*  Returns       : void
******************************************************************************/
void StatMemDiagPostMoveBlockInPartition(BOOLEAN is_start)
{
    ULONG                   curr_time    = OSTimeGet();
    ULONG                   time_diff;
    COMPACT_STAT_DETAILS    *task_detail = &statMoveBlockInPartition[GET_INDEX_FROM_HASH_TABLE(statMoveBlockInPartitionHashKey)];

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
*  Function Name : StatMemDiagPostShuffleBlockInPartition
*  Description   : Trace the API ShuffleBlockInPartition() in mcompact.c
*  Parameters    : is_start: TRUE - in API Entry, FALSE - in API exit
*  Returns       : void
******************************************************************************/
void StatMemDiagPostShuffleBlockInPartition(BOOLEAN is_start)
{
    ULONG                   curr_time    = OSTimeGet();
    ULONG                   time_diff;
    COMPACT_STAT_DETAILS    *task_detail = &statShuffleBlockInPartition[GET_INDEX_FROM_HASH_TABLE(statShuffleBlockInPartitionHashKey)];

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

#endif /* CMI_MEMORY_USAGE_STAT_ENABLE */

