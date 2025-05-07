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
*  Task/Module Name    :  CMI memory statistics                               *
*  File Name           :  cmi_stat.h                                          *
*  Description         :  API's for accessing the module                      *
*  Author              :  dchellam and karkaliy                               *
*                                                                             *
*******************************************************************************/

#ifndef _CMI_STAT_H
#define _CMI_STAT_H

#ifdef __cplusplus
extern "C" {            /* Assume C declarations for C++ */
#endif  /* __cplusplus */

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

#define CMM_STAT_MAX_NUM_TASKS_INVOLVED                         (15)
#define GET_INDEX_FROM_HASH_TABLE(_HASH_TBL_)                   StatMemDiagGetHashValue(_HASH_TBL_, sizeof(_HASH_TBL_))
#define GET_NUM_ALLOTTED_HASH_VALUES(_HASH_TBL_)                (_HASH_TBL_[0])

#ifdef CMI_MEMORY_USAGE_STAT_ENABLE
#define MEM_USAGE_STAT_DBG(_ARGS_,... )                         CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,__FUNCTION__, _ARGS_, ##__VA_ARGS__))
#define MEM_USAGE_PARAMS_DBG(_ARGS_,... )                       /* CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,__FUNCTION__, _ARGS_, ##__VA_ARGS__)) */
#define MEM_USAGE_STAT_DBG_DEF_PTN(_ARGS_,... )                 /* CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,__FUNCTION__, _ARGS_, ##__VA_ARGS__)) */

/* Post the partitions info for marking statistics */
#define MEM_DIAG_POST_DEF_PTN_INFO(_base_addr_, _size_)         StatMemDiagPostDefaultPatitionInfo((void*)_base_addr_, (ULONG)_size_);
#define MEM_DIAG_POST_USR_PTN_INFO(_base_addr_, _size_, _tag_)  StatMemDiagPostUserPatitionInfo((void*)_base_addr_, (ULONG)_size_, (void*)_tag_);

/* Used in compaction of default partition */
#define MEM_DIAG_POST_CMPT_TIME_START()                         StatMemDiagPostCompact(TRUE);
#define MEM_DIAG_POST_CMPT_TIME_END()                           StatMemDiagPostCompact(FALSE);

#define MEM_DIAG_POST_BG_CMPT_TIME_START()                      StatMemDiagPostBackgroundCompact(TRUE);
#define MEM_DIAG_POST_BG_CMPT_TIME_END()                        StatMemDiagPostBackgroundCompact(FALSE);

#define MEM_DIAG_POST_MOVBLK_TIME_START()                       StatMemDiagPostMoveBlock(TRUE);
#define MEM_DIAG_POST_MOVBLK_TIME_END()                         StatMemDiagPostMoveBlock(FALSE);

#define MEM_DIAG_POST_SFLBLK_TIME_START()                       StatMemDiagPostShuffleBlock(TRUE);
#define MEM_DIAG_POST_SFLBLK_TIME_END()                         StatMemDiagPostShuffleBlock(FALSE);

/* Used in compaction of user partitions */
#define MEM_DIAG_POST_CMPT_PTN_TIME_START()                     StatMemDiagPostCompactInPartition(TRUE);
#define MEM_DIAG_POST_CMPT_PTN_TIME_END()                       StatMemDiagPostCompactInPartition(FALSE);

#define MEM_DIAG_POST_BG_CMPT_PTN_TIME_START()                  StatMemDiagPostBackgroundCompactInPartition(TRUE);
#define MEM_DIAG_POST_BG_CMPT_PTN_TIME_END()                    StatMemDiagPostBackgroundCompactInPartition(FALSE);

#define MEM_DIAG_POST_MOVBLK_PTN_TIME_START()                   StatMemDiagPostMoveBlockInPartition(TRUE);
#define MEM_DIAG_POST_MOVBLK_PTN_TIME_END()                     StatMemDiagPostMoveBlockInPartition(FALSE);

#define MEM_DIAG_POST_SFLBLK_PTN_TIME_START()                   StatMemDiagPostShuffleBlockInPartition(TRUE);
#define MEM_DIAG_POST_SFLBLK_PTN_TIME_END()                     StatMemDiagPostShuffleBlockInPartition(FALSE);

#else   /* !CMI_MEMORY_USAGE_STAT_ENABLE */

#define MEM_USAGE_STAT_DBG(_ARGS_,... )                         /* No operation */
#define MEM_USAGE_PARAMS_DBG(_ARGS_,... )                       /* No operation */
#define MEM_USAGE_STAT_DBG_DEF_PTN(_ARGS_,... )                 /* No operation */

/* Post the partitions info for marking statistics */
#define MEM_DIAG_POST_DEF_PTN_INFO(_base_addr_, _size_)         /* No operation */
#define MEM_DIAG_POST_USR_PTN_INFO(_base_addr_, _size_, _tag_)  /* No operation */

/* Used in compaction of default partition */
#define MEM_DIAG_POST_CMPT_TIME_START()                         /* No operation */
#define MEM_DIAG_POST_CMPT_TIME_END()                           /* No operation */

#define MEM_DIAG_POST_BG_CMPT_TIME_START()                      /* No operation */
#define MEM_DIAG_POST_BG_CMPT_TIME_END()                        /* No operation */

#define MEM_DIAG_POST_MOVBLK_TIME_START()                       /* No operation */
#define MEM_DIAG_POST_MOVBLK_TIME_END()                         /* No operation */

#define MEM_DIAG_POST_SFLBLK_TIME_START()                       /* No operation */
#define MEM_DIAG_POST_SFLBLK_TIME_END()                         /* No operation */

/* Used in compaction of user partitions */
#define MEM_DIAG_POST_CMPT_PTN_TIME_START()                     /* No operation */
#define MEM_DIAG_POST_CMPT_PTN_TIME_END()                       /* No operation */

#define MEM_DIAG_POST_BG_CMPT_PTN_TIME_START()                  /* No operation */
#define MEM_DIAG_POST_BG_CMPT_PTN_TIME_END()                    /* No operation */

#define MEM_DIAG_POST_MOVBLK_PTN_TIME_START()                   /* No operation */
#define MEM_DIAG_POST_MOVBLK_PTN_TIME_END()                     /* No operation */

#define MEM_DIAG_POST_SFLBLK_PTN_TIME_START()                   /* No operation */
#define MEM_DIAG_POST_SFLBLK_PTN_TIME_END()                     /* No operation */

#endif /* CMI_MEMORY_USAGE_STAT_ENABLE */

/*******************************************************************************
 *                               typedefs                                      *
 ******************************************************************************/

typedef struct compact_stat_details
{
    ULONG                           start_time;
    ULONG                           end_time;

    ULONG                           num_count_exec;              /* Total number of calls made for the specific function */
    ULONG                           max_time_taken_ticks;        /* Time difference between the start and end, and the max value of the diff */
    ULONG                           max_time_taken_at;           /* OSTimeGet() value at the max time taken */
    ULONG                           time_at_first_executed;      /* OSTimeGet() value at the first execution */
    ULONG                           time_at_last_executed;       /* OSTimeGet() value at the last execution */
    UBYTE                           owner_task_id;               /* Task context ID calling for operation */

}COMPACT_STAT_DETAILS;

typedef struct cmm_stat_partition_info
{
    UBYTE                           ptn_owner_task_id;
    void                            *base_addr;
    ULONG                           size;
    void                            *tag;
    ULONG                           unfrag_memory;
    ULONG                           total_free_memory;
    ULONG                           create_time;
}CMM_STAT_PARTITION_INFO;

/*******************************************************************************
 *                               prototypes                                    *
 ******************************************************************************/

/*----------------------------------  stats.c  --------------------------------*/

/*******************************************************************************
*  Function Name : CMIMemoryGetTaskStats
*  Description   : Get the cmm stats of specific task by providing task ID.
*  Parameters    : task_id and cmm_stats to fill the statistics
*  Returns       : STATUS : OK - success, ERROR - failure.
******************************************************************************/
STATUS CMIMemoryGetTaskStats(UBYTE  task_id, CMM_STATS *cmm_stats);

/*******************************************************************************
*  Function Name : CMIGetStatMemDiagInfo
*  Description   : Get the default partition information.
*  Parameters    : statInfo - default partition info struct to fill.
*  Returns       : void
******************************************************************************/
void CMIGetStatMemDiagInfo(CMM_STAT_PARTITION_INFO *statInfo);

/*******************************************************************************
*  Function Name : StatMemDiagPostDefaultPatitionInfo
*  Description   : Store the default partition information.
*  Parameters    : base_addr - of default partition, size - size of the partition
*  Returns       : void
******************************************************************************/
void StatMemDiagPostDefaultPatitionInfo(void *base_addr, ULONG size );

/*******************************************************************************
*  Function Name : StatMemDiagPostCompact
*  Description   : Trace the API Compact() in compact.c
*  Parameters    : is_start: TRUE - in API Entry, FALSE - in API exit
*  Returns       : void
******************************************************************************/
void StatMemDiagPostCompact(BOOLEAN is_start);

/*******************************************************************************
*  Function Name : StatMemDiagPostBackgroundCompact
*  Description   : Trace the API BackgroundCompact() in compact.c
*  Parameters    : is_start: TRUE - in API Entry, FALSE - in API exit
*  Returns       : void
******************************************************************************/
void StatMemDiagPostBackgroundCompact(BOOLEAN is_start);

/*******************************************************************************
*  Function Name : StatMemDiagPostMoveBlock
*  Description   : Trace the API MoveBlock() in compact.c
*  Parameters    : is_start: TRUE - in API Entry, FALSE - in API exit
*  Returns       : void
******************************************************************************/
void StatMemDiagPostMoveBlock(BOOLEAN is_start);

/*******************************************************************************
*  Function Name : StatMemDiagPostShuffleBlock
*  Description   : Trace the API ShuffleBlock() in compact.c
*  Parameters    : is_start: TRUE - in API Entry, FALSE - in API exit
*  Returns       : void
******************************************************************************/
void StatMemDiagPostShuffleBlock(BOOLEAN is_start);

/*******************************************************************************
*  Function Name : StatMemDiagGetHashValue
*  Description   : Provide a hash value from the hash_table provided.
*  Parameters    : hash_table - hash table base, table_size - max number of hash values.
*  Returns       : hash_value
******************************************************************************/
UBYTE StatMemDiagGetHashValue(UBYTE *hash_table, ULONG table_size);


/*----------------------------------  mstats.c  -----------------------------*/

/*******************************************************************************
*  Function Name : CMIMemoryGetTaskStatsInPartition
*  Description   : Get the cmm stats of specific task by providing task ID.
*  Parameters    : task_id and cmm_stats to fill the statistics, in_p_tag - for unfrag, total free mem size.
*  Returns       : STATUS : OK - success, ERROR - failure.
******************************************************************************/
STATUS CMIMemoryGetTaskStatsInPartition(UBYTE task_id, PARTITION_TAG *in_p_tag, CMM_STATS *cmm_stats);

/*******************************************************************************
*  Function Name : CMIGetStatMemDiagInPartitionInfo
*  Description   : Get the partition information like base_addr, size, tag, etc.
*  Parameters    : task_id, statInfo - partition info struct to fill.
*  Returns       : void
******************************************************************************/
void CMIGetStatMemDiagInPartitionInfo(ULONG task_id, CMM_STAT_PARTITION_INFO *statInfo);

/*******************************************************************************
*  Function Name : StatMemDiagPostUserPatitionInfo
*  Description   : Store the user partition information.
*  Parameters    : base_addr, size and tag - of user partition.
*  Returns       : void
******************************************************************************/
void StatMemDiagPostUserPatitionInfo(void *base_addr, ULONG size, void *tag );

/*******************************************************************************
*  Function Name : StatMemDiagPostCompactInPartition
*  Description   : Trace the API CompactInPartition() in mcompact.c
*  Parameters    : is_start: TRUE - in API Entry, FALSE - in API exit
*  Returns       : void
******************************************************************************/
void StatMemDiagPostCompactInPartition(BOOLEAN is_start);

/*******************************************************************************
*  Function Name : StatMemDiagPostBackgroundCompactInPartition
*  Description   : Trace the API BackgroundCompactInPartition() in mcompact.c
*  Parameters    : is_start: TRUE - in API Entry, FALSE - in API exit
*  Returns       : void
******************************************************************************/
void StatMemDiagPostBackgroundCompactInPartition(BOOLEAN is_start);

/*******************************************************************************
*  Function Name : StatMemDiagPostMoveBlockInPartition
*  Description   : Trace the API MoveBlockInPartition() in mcompact.c
*  Parameters    : is_start: TRUE - in API Entry, FALSE - in API exit
*  Returns       : void
******************************************************************************/
void StatMemDiagPostMoveBlockInPartition(BOOLEAN is_start);

/*******************************************************************************
*  Function Name : StatMemDiagPostShuffleBlockInPartition
*  Description   : Trace the API ShuffleBlockInPartition() in mcompact.c
*  Parameters    : is_start: TRUE - in API Entry, FALSE - in API exit
*  Returns       : void
******************************************************************************/
void StatMemDiagPostShuffleBlockInPartition(BOOLEAN is_start);


#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif /* _CMI_STAT_H */

