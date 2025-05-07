/******************************************************************************
*           Copyright (c) 2018       : CISCO                                  *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in CISCO                           *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :                                                      *
*  Task/Module Name    :  Compacting Memory Manager                           *
*  File Name           :  stats_test.c                                        *
*  Description         :  Records and outputs stats and significant events.   *
*  Author              :  dchellam                                            *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*
*  Last Modification
*  -----------------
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

#include "cmm_int.h"
#include "coretask.h"
#include "cmm_stat.h"

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

/*max_string_length to be used by out_string */
#define MAX_STRING_LENGTH      (400)
#define TEMP_LENGTH            (16)

/*******************************************************************************
 *                               Global variables                              *
 ******************************************************************************/

extern COMPACT_STAT_DETAILS statBackgroundCompact [CMM_STAT_MAX_NUM_TASKS_INVOLVED],
                            statCompact [CMM_STAT_MAX_NUM_TASKS_INVOLVED],
                            statMoveBlock [CMM_STAT_MAX_NUM_TASKS_INVOLVED],
                            statShuffleBlock [CMM_STAT_MAX_NUM_TASKS_INVOLVED];

extern COMPACT_STAT_DETAILS statBackgroundCompactInPartition [CMM_STAT_MAX_NUM_TASKS_INVOLVED],
                            statCompactInPartition [CMM_STAT_MAX_NUM_TASKS_INVOLVED],
                            statMoveBlockInPartition [CMM_STAT_MAX_NUM_TASKS_INVOLVED],
                            statShuffleBlockInPartition [CMM_STAT_MAX_NUM_TASKS_INVOLVED];

extern UBYTE statBackgroundCompactHashKey [NO_OF_TASKS+1];
extern UBYTE statCompactHashKey [NO_OF_TASKS+1];
extern UBYTE statMoveBlockHashKey [NO_OF_TASKS+1];
extern UBYTE statShuffleBlockHashKey [NO_OF_TASKS+1];

extern UBYTE statBackgroundCompactInPartitionHashKey [NO_OF_TASKS+1];
extern UBYTE statCompactInPartitionHashKey [NO_OF_TASKS+1];
extern UBYTE statMoveBlockInPartitionHashKey [NO_OF_TASKS+1];
extern UBYTE statShuffleBlockInPartitionHashKey [NO_OF_TASKS+1];

/*******************************************************************************
 *                         Local Function prototypes                           *
 ******************************************************************************/
static void OutputDefaultPartitionCompactStats(void);
static void OutputUserPartitionCompactStats(void);
static void OutputPartitionInfo(CMM_STAT_PARTITION_INFO   *stat_info);

/*******************************************************************************
 *                               Function definitions                          *
 ******************************************************************************/

static void OutputDefaultPartitionCompactStats(void)
{
    UBYTE                index;
    UBYTE                out_string[MAX_STRING_LENGTH] = {0};
    COMPACT_STAT_DETAILS *stat_details = NULL;

    OutputString("--------------------------------------------------------------------------------------------------------------");
    OutputString("Task       Function                       NumCalled  FirstCall  LastCall   MaxTimeTkn MaxTimeTknAt");
    OutputString("                                                     (Time)     (Time)     (Duration) (Time)");
    OutputString("--------------------------------------------------------------------------------------------------------------");

    /* forground compaction, ie caller context compaction details. */
    for(index = 0; index < GET_NUM_ALLOTTED_HASH_VALUES(statCompactHashKey); ++index)
    {
        stat_details = &statCompact[index];
        sprintf(out_string, "%-10u %-30.30s %-10u %-10u %-10u %-10u %-10u", stat_details->owner_task_id, "Compact",
            stat_details->num_count_exec, stat_details->time_at_first_executed, stat_details->time_at_last_executed, 
            stat_details->max_time_taken_ticks, stat_details->max_time_taken_at );
        OutputString(out_string);
    }

    /* Background compaction, ie compaction in cmmtask context */
    for(index = 0; index < GET_NUM_ALLOTTED_HASH_VALUES(statBackgroundCompactHashKey); ++index)
    {
        stat_details = &statBackgroundCompact[index];
        sprintf(out_string, "%-10u %-30.30s %-10u %-10u %-10u %-10u %-10u", stat_details->owner_task_id, "BackgroundCompact",
            stat_details->num_count_exec, stat_details->time_at_first_executed, stat_details->time_at_last_executed, 
            stat_details->max_time_taken_ticks, stat_details->max_time_taken_at );
        OutputString(out_string);
    }

    /* MoveBlock calls from both Bg & Fg compaction */
    for(index = 0; index < GET_NUM_ALLOTTED_HASH_VALUES(statMoveBlockHashKey); ++index)
    {
        stat_details = &statMoveBlock[index];
        sprintf(out_string, "%-10u %-30.30s %-10u %-10u %-10u %-10u %-10u", stat_details->owner_task_id, "MoveBlock",
            stat_details->num_count_exec, stat_details->time_at_first_executed, stat_details->time_at_last_executed, 
            stat_details->max_time_taken_ticks, stat_details->max_time_taken_at );
        OutputString(out_string);
    }

    /* ShuffleBlock calls from both Bg & Fg compaction */
    for(index = 0; index < GET_NUM_ALLOTTED_HASH_VALUES(statShuffleBlockHashKey); ++index)
    {
        stat_details = &statShuffleBlock[index];
        sprintf(out_string, "%-10u %-30.30s %-10u %-10u %-10u %-10u %-10u", stat_details->owner_task_id, "ShuffleBlock",
            stat_details->num_count_exec, stat_details->time_at_first_executed, stat_details->time_at_last_executed, 
            stat_details->max_time_taken_ticks, stat_details->max_time_taken_at );
        OutputString(out_string);
    }
    OutputString("--------------------------------------------------------------------------------------------------------------");
}

static void OutputUserPartitionCompactStats(void)
{
    UBYTE                index;
    UBYTE                out_string[MAX_STRING_LENGTH] = {0};
    COMPACT_STAT_DETAILS *stat_details = NULL;

    OutputString("--------------------------------------------------------------------------------------------------------------");
    OutputString("Task       Function                       NumCalled  FirstCall  LastCall   MaxTimeTkn MaxTimeTknAt");
    OutputString("                                                     (Time)     (Time)     (Duration) (Time)");
    OutputString("--------------------------------------------------------------------------------------------------------------");

    /* forground compaction, ie caller context compaction details. */
    for(index = 0; index < GET_NUM_ALLOTTED_HASH_VALUES(statCompactInPartitionHashKey); ++index)
    {
        stat_details = &statCompactInPartition[index];
        sprintf(out_string, "%-10u %-30.30s %-10u %-10u %-10u %-10u %-10u", stat_details->owner_task_id, "CompactInPartition",
            stat_details->num_count_exec, stat_details->time_at_first_executed, stat_details->time_at_last_executed, 
            stat_details->max_time_taken_ticks, stat_details->max_time_taken_at );
        OutputString(out_string);
    }

    /* Background compaction, ie compaction in cmmtask context */
    for(index = 0; index < GET_NUM_ALLOTTED_HASH_VALUES(statBackgroundCompactInPartitionHashKey); ++index)
    {
        stat_details = &statBackgroundCompactInPartition[index];
        sprintf(out_string, "%-10u %-30.30s %-10u %-10u %-10u %-10u %-10u", stat_details->owner_task_id, "BackgroundCompactInPartition",
            stat_details->num_count_exec, stat_details->time_at_first_executed, stat_details->time_at_last_executed, 
            stat_details->max_time_taken_ticks, stat_details->max_time_taken_at );
        OutputString(out_string);
    }

    /* MoveBlock calls from both Bg & Fg compaction */
    for(index = 0; index < GET_NUM_ALLOTTED_HASH_VALUES(statMoveBlockInPartitionHashKey); ++index)
    {
        stat_details = &statMoveBlockInPartition[index];
        sprintf(out_string, "%-10u %-30.30s %-10u %-10u %-10u %-10u %-10u", stat_details->owner_task_id, "MoveBlockInPartition",
            stat_details->num_count_exec, stat_details->time_at_first_executed, stat_details->time_at_last_executed, 
            stat_details->max_time_taken_ticks, stat_details->max_time_taken_at );
        OutputString(out_string);
    }

    /* ShuffleBlock calls from both Bg & Fg compaction */
    for(index = 0; index < GET_NUM_ALLOTTED_HASH_VALUES(statShuffleBlockInPartitionHashKey); ++index)
    {
        stat_details = &statShuffleBlockInPartition[index];
        sprintf(out_string, "%-10u %-30.30s %-10u %-10u %-10u %-10u %-10u", stat_details->owner_task_id, "ShuffleBlockInPartition",
            stat_details->num_count_exec, stat_details->time_at_first_executed, stat_details->time_at_last_executed, 
            stat_details->max_time_taken_ticks, stat_details->max_time_taken_at );
        OutputString(out_string);
    }
    OutputString("--------------------------------------------------------------------------------------------------------------");
}


static void OutputPartitionInfo(CMM_STAT_PARTITION_INFO             *stat_info)
{
    UBYTE   nameArray[TEMP_LENGTH] = {0};
    UBYTE   TagArray[TEMP_LENGTH] = {0};
    UBYTE   out_string[MAX_STRING_LENGTH] = {0};

    if(NULL == stat_info->tag)
    {
        sprintf(nameArray, "CmmHeap_%u", stat_info->ptn_owner_task_id);
        sprintf(TagArray, "-");
    }
    else
    {
        sprintf(nameArray, "Task_%u", stat_info->ptn_owner_task_id);
        sprintf(TagArray, "0x%X", stat_info->tag);
    }

    sprintf(out_string, "%-14.14s 0x%-10X %-12u %-12.12s %-12u %-12u %-12u", nameArray,
            stat_info->base_addr, stat_info->size, TagArray, stat_info->unfrag_memory, stat_info->total_free_memory, stat_info->create_time );

    OutputString(out_string);
}

void main_key_press_to_output_all_statistics(void)
{
    ULONG                   task_id = 0;
    CMM_STAT_PARTITION_INFO stat_info = {0},
                            stat_info_in_ptn = {0};
    CMM_STATS               cmm_stats = {0};
    UBYTE                   out_string[MAX_STRING_LENGTH] = {0};
    unsigned int            task_memory = 0,
                            task_locked_memory = 0,
                            task_blocks = 0,
                            task_locked_blocks = 0,
                            task_requests = 0,
                            task_releases = 0,
                            task_peak_mem_usage = 0,
                            task_max_mem_alloc_size = 0;

    sprintf(out_string, "----------PRINT CMM STATISTICS DETAILS----------");
    OutputString(out_string);

    sprintf(out_string, "CMM Task Priority UCOS[%u] Printed Time[%lu]", CMM_PRIORITY, OSTimeGet());
    OutputString(out_string);

    OutputString("\n*************************************");
    OutputString("TOTAL AVAILABLE PARTITION INFORMATION:");
    OutputString("*************************************\n");
    OutputString("--------------------------------------------------------------------------------------------------------------");
    OutputString("Owner/Tsk      Base_Addr    Size         Tag          UnfragMem    TotFree      Created");
    OutputString("                            (Bytes)                   (Bytes)      (Bytes)      (Time)");
    OutputString("--------------------------------------------------------------------------------------------------------------");

    CMIGetStatMemDiagInfo(&stat_info);
    CMIMemoryGetTaskStats(task_id, &cmm_stats);
    stat_info.unfrag_memory = cmm_stats.unfrag_memory;
    stat_info.total_free_memory = cmm_stats.total_free_memory;
    OutputPartitionInfo(&stat_info);

    for(task_id = 0; task_id < NO_OF_TASKS; ++task_id)
    {
        CMIGetStatMemDiagInPartitionInfo(task_id, &stat_info_in_ptn);
        if(NULL != stat_info_in_ptn.tag)
        {
            CMIMemoryGetTaskStatsInPartition(task_id, stat_info_in_ptn.tag, &cmm_stats);
            stat_info_in_ptn.unfrag_memory = cmm_stats.unfrag_memory;
            stat_info_in_ptn.total_free_memory = cmm_stats.total_free_memory;
            OutputPartitionInfo(&stat_info_in_ptn);
            memset(&stat_info_in_ptn, 0, sizeof(stat_info_in_ptn));
            memset(&cmm_stats, 0, sizeof(cmm_stats));
        }
    }
    OutputString("--------------------------------------------------------------------------------------------------------------\n");


    OutputString("\n****************************************");
    OutputString("INDIVIDUAL PARTITION INFORMATION:");
    OutputString("****************************************\n");

#if (STAT_DETAIL != 0)
    OutputString("Default Partition Info(CMM Heap):");
    OutputString("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~");

    OutputString("--------------------------------------------------------------------------------------------------------------");
    OutputString("Task       NumReq     NumRel     PeakUsg    TotBlksAct BlksLocked LockedSize TotSizAloc LarSizAloc");
    OutputString("                                 (Bytes)                          (Bytes)    (Bytes)    (Bytes)");
    OutputString("--------------------------------------------------------------------------------------------------------------");

    for(task_id = 0; task_id < NO_OF_TASKS; ++task_id)
    {
        CMIMemoryGetTaskStats(task_id, &cmm_stats);

        if(0 != cmm_stats.task_requests)
        {
            sprintf(out_string, "%-10u %-10u %-10u %-10u %-10u %-10u %-10u %-10u %-10u",
                    task_id, cmm_stats.task_requests, cmm_stats.task_releases, cmm_stats.task_peak_memory_usage, cmm_stats.task_blocks,
                    cmm_stats.task_locked_blocks, cmm_stats.task_locked_memory, cmm_stats.task_memory, cmm_stats.task_largest_alloc_size);
            OutputString(out_string);
        }
        memset(&cmm_stats, 0, sizeof(cmm_stats));
    }
    OutputString("--------------------------------------------------------------------------------------------------------------\n");

    OutputString("User Partition Info:");
    OutputString("~~~~~~~~~~~~~~~~~~~~");

    OutputString("--------------------------------------------------------------------------------------------------------------");
    OutputString("Task       NumReq     NumRel     PeakUsg    TotBlksAct BlksLocked LockedSize TotSizAloc LarSizAloc");
    OutputString("                                 (Bytes)                          (Bytes)    (Bytes)    (Bytes)");
    OutputString("--------------------------------------------------------------------------------------------------------------");

    for(task_id = 0; task_id < NO_OF_TASKS; ++task_id)
    {
        CMIMemoryGetTaskStatsInPartition(task_id, NULL, &cmm_stats);
        if(0 != cmm_stats.task_requests)
        {
            sprintf(out_string, "%-10u %-10u %-10u %-10u %-10u %-10u %-10u %-10u %-10u",
                    task_id, cmm_stats.task_requests, cmm_stats.task_releases, cmm_stats.task_peak_memory_usage, cmm_stats.task_blocks,
                    cmm_stats.task_locked_blocks, cmm_stats.task_locked_memory, cmm_stats.task_memory, cmm_stats.task_largest_alloc_size);
            OutputString(out_string);
        }
        memset(&cmm_stats, 0, sizeof(cmm_stats));
    }
    OutputString("--------------------------------------------------------------------------------------------------------------");
#else
    OutputString("Enable STAT_DETAIL define to get this statistics");
#endif /* STAT_DETAIL */

    OutputString("\n\n***********************");
    OutputString("COMPACTION INFORMATION:");
    OutputString("***********************\n");

    OutputString("Default Partition Info(CMM Heap):");
    OutputString("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~");
    OutputDefaultPartitionCompactStats();

    OutputString("\nUser Partition Info:");
    OutputString("~~~~~~~~~~~~~~~~~~~~");
    OutputUserPartitionCompactStats();
    OutputString("\n\n");
}

