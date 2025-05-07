/*****************************************************************************
*  Copyright (c) 2020  : Synamedia, All rights reserved
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core
*  Task/Module Name    : Compacting Memory Manager
*  File Name           : cmm_part.h
*  Author              : LokeshB
*  Originated          :
*
*  Description         : Internal CMM header file.
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   lokeshb  $$Date:   Mar 22 2007 18:25:32  $
*
******************************************************************************/

#ifndef MEM_MAN_PART_HEADER_INC
#define MEM_MAN_PART_HEADER_INC

#include "cmm_int.h"

#define PARTITION_BLOCK_SIZE (sizeof(PARTITION_BLOCK))

/* Structure of Partition Control Block */

/************************************************************************
 * 	All the global information that is in existing CMM
 *	will go into the partition control block.
 *	This information is necessary for every partition since each
 *	partition will act as heap space.
 ***********************************************************************/

typedef struct partition_s
{
    /* Below three symbols are not required for user heap */
    /* size_t   partition_size;         size of the partition */
    /* UBYTE    discard_lockcount;      discard and lock_count data */
    /* UBYTE    state_owner;            state and owner data */

    size_t  total_free_space;       /* free available space in bytes */
    UBYTE   *p_heap_start;          /* start of the memory block */
    UBYTE   *p_heap_end;            /* end of the partition */
    BLOCK_LOG *end_of_list_ptr;     /* pointer to the end of the list */
    BLOCK_LOG *p_top_log;           /* pointer for the next memory tag to go */
    BLOCK_LOG *first_link;          /* first memory block link */
    BLOCK_LOG *last_link;           /* last memory block link */
    BLOCK_LOG *last_used_link;      /* last recently used memory block */
    OS_EVENT *p_CMM_event;
    size_t  discard_size[MAX_DISCARD + 2];
    USHORT threshold;               /* CQ870053: Fragmentation threshold of the partition which ranges from 0-100%*/ 
    struct partition_s *next_partition; /* pointer to next partition if user creates
                                           multiple partitions */
    BOOLEAN do_compaction;          /* Flag is used to determine Whether to perform compaction or not for a partition.
	                                  If this is false, the compact function will only search for a hole to fill the request */
    OVERRIDE_MEMMOVE override_memmove; /* Pointer to the move function to be used for compaction*/
    ULONG baseAlignment;
}PARTITION_BLOCK;

/* CQ870053: Threshold values used for compaction control in terms of percentage*/
#define MIN_COMPACTION_THRESHOLD 		 (0)
#define MAX_COMPACTION_THRESHOLD 		 (200)
#define MAX_ALLOWED_COMPACTION_THRESHOLD (100)

/* Function Prototypes */

/* see PRequest.c */
GLOBAL STATUS CMIPartitionRequest(PARTITION_TAG *p_tag,
                                    size_t size,
                                    void *base_addr);
/* see PRequest.c */
GLOBAL STATUS CMIPartitionRequestWithBaseAlignment(PARTITION_TAG *p_tag,
                                                        size_t size,
                                                        void *base_addr,
                                                        size_t baseAlignment);
/* see PRequest.c */
GLOBAL void CMIPartitionOverrideMemmove (PARTITION_TAG p_tag,
                                         OVERRIDE_MEMMOVE override_memmove);

/* see PRelease.c */
GLOBAL STATUS CMIPartitionRelease(PARTITION_TAG p_tag);

/* see MRequest.c */
GLOBAL STATUS CMIMemoryRequestInPartition(PARTITION_TAG	p_tag,
                                                MEMORY_TAG *m_tag,
                                                UBYTE discard,
                                                size_t size);
/* see MRelease.c */
GLOBAL STATUS CMIMemoryReleaseInPartition(PARTITION_TAG p_tag,
										  MEMORY_TAG	*m_tag);

/* see MRequest.c */
GLOBAL size_t GetUnfragSizeInPartition(PARTITION_TAG *p_tag);

/* see MDiscard.c */
GLOBAL BOOLEAN DiscardInPartition(PARTITION_TAG *in_p_tag,
								  size_t request_size,
								  UBYTE request_discard);

/* see MCompact.c */
GLOBAL BOOLEAN CompactInPartition(PARTITION_TAG *in_p_tag,
								  size_t request_size,
								  BLOCK_LOG **p_hole_start);

GLOBAL void BackgroundCompactInPartition(PARTITION_TAG *in_p_tag);

/* MLock.c */
STATUS CMIMemoryLockInPartition(PARTITION_TAG in_p_tag, MEMORY_TAG tag_in, void **point);

/* MLock.c */
STATUS CMIMemoryUnlockInPartition( PARTITION_TAG in_p_tag, MEMORY_TAG tag_in );

/* see MStats.c */
STATUS CMIMemoryGetStatsInPartition(PARTITION_TAG *in_p_tag, CMM_STATS *cmm_stats);

/* see MStats.c */
void OutputStatsInPartition(PARTITION_TAG *in_p_tag);

/* see MStats.c */
void StatCollectInPartition(PARTITION_TAG *in_p_tag, UBYTE event_code, BLOCK_LOG *tag);
STATUS CMIGetLargestFreeMemoryInPartition(PARTITION_TAG in_p_tag, MEMORY_INFO *free_memory_info);


#endif /* MEM_MAN_PART_HEADER_INC */

