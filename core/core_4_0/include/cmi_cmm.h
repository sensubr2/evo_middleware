/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 2.5
*  Task/Module Name    : Compacting Memory Manager
*  File Name           : CMI_CMM.h
*  Author              : Nick Howroyd
*  Originated          :
*
*  Description         :Core CMM header file.
*                      :See Tech Pubs 1134
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   vimaladhithank  $$Date:   Jul 18 2007 14:52:50  $
*
******************************************************************************/

#ifndef MEM_MAN_CMI_HEADER_INC
#define MEM_MAN_CMI_HEADER_INC

#include "api_cmm.h"

#ifdef CMI_SAFE_MEM_CHECK
/* For CMI file and line debugs */
#define CMIMemoryRelease(tag) CMIMemoryRelease_Debug(tag, __FILE__, __LINE__)
#define CMIMemoryLock(tag, ptr) CMIMemoryLock_Debug(tag, ptr, __FILE__, __LINE__)
#define CMIMemoryUnlock(tag) CMIMemoryUnlock_Debug(tag, __FILE__, __LINE__)

/*Main function prototypes*/
/*see "release.c"*/
STATUS CMIMemoryRelease_Debug(MEMORY_TAG *tag_in, char* file_name, ULONG line_no);
/*see "lock.c"*/
STATUS CMIMemoryLock_Debug(MEMORY_TAG tag, void **ptr, char* file_name, ULONG line_no);
/*see "lock.c"*/
STATUS CMIMemoryUnlock_Debug(MEMORY_TAG tag, char* file_name, ULONG line_no);
#else
/*see "release.c"*/
STATUS CMIMemoryRelease(MEMORY_TAG *tag);
/*see "lock.c"*/
STATUS CMIMemoryLock(MEMORY_TAG tag, void **ptr);
/*see "lock.c"*/
STATUS CMIMemoryUnlock(MEMORY_TAG tag);
#endif

/*see "request.c"*/
#ifdef MEMORY_LEAK_ANALYSIS
#define CMIMemoryRequest(p_tag, discard, size) CMIMemoryRequest_Debug(p_tag, discard, size, __FILE__, __LINE__)
STATUS CMIMemoryRequest_Debug(MEMORY_TAG *p_tag, UBYTE discard, size_t size, char* file_name, ULONG line_no);
#else 
STATUS CMIMemoryRequest(MEMORY_TAG *p_tag, UBYTE discard, size_t size);
#endif

/*see "setdisc.c"*/
STATUS CMIMemorySetDiscard(MEMORY_TAG tag, UBYTE discard);
/*see "setdisc.c"*/
STATUS CMIMemoryGetDiscard(MEMORY_TAG tag, UBYTE *discard);
/*see "owner.c"*/
STATUS CMIMemoryBecomeOwner(MEMORY_TAG tag);
/*see "stats.c"*/
STATUS CMIMemoryGetStats(CMM_STATS *cmm_stats);
STATUS CMIGetLargestFreeMemory(MEMORY_INFO *free_memory_info);

/* Function Prototypes */

/* see PRequest.c */
STATUS CMIPartitionRequest(PARTITION_TAG *p_tag,
                                  size_t        size,
                                  void          *base_addr);

/* see PRelease.c */
STATUS CMIPartitionRelease(PARTITION_TAG p_tag);

/* see MRequest.c */
STATUS CMIMemoryRequestInPartition(PARTITION_TAG    p_tag,
                                          MEMORY_TAG    *m_tag,
                                          UBYTE         discard,
                                          size_t        size);
/* see MRelease.c */
STATUS CMIMemoryReleaseInPartition(PARTITION_TAG    p_tag,
                                          MEMORY_TAG    *m_tag);

/* see MRequest.c */
size_t GetUnfragSizeInPartition(PARTITION_TAG *p_tag);

/* see MDiscard.c */
BOOLEAN DiscardInPartition(PARTITION_TAG *in_p_tag,
                                  size_t request_size,
                                  UBYTE request_discard);

/* MLock.c */
STATUS CMIMemoryLockInPartition(PARTITION_TAG in_p_tag, MEMORY_TAG tag_in, void **point);

/* MLock.c */
STATUS CMIMemoryUnlockInPartition( PARTITION_TAG in_p_tag, MEMORY_TAG tag_in );

/* see MStats.c */
STATUS CMIMemoryGetStatsInPartition(PARTITION_TAG *in_p_tag, CMM_STATS *cmm_stats);

/*******************************************************************************
 *
 *  Function Name : CMIMemoryShrink
 *  Description   : Core, memory shrink function
 *
 *  Parameters    : tag_in
 *                         shrink amount - size to reduce the block size by
 *  Changes        : tag->size, total_free_memory
 *  Returns         : STATUS result - OK if new size >= 0 else ERROR
 *
 ******************************************************************************/
STATUS CMIMemoryShrink(MEMORY_TAG *tag_in, USHORT shrink_amount);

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
STATUS CMITagValid(MEMORY_TAG tag);

/*******************************************************************************
 *
 *  Function Name : CMIMemorySafeCheck
 *  Description   : This function is called for MemoryTag check.
 *                  If the tag is not present in the currently used tags,
 *                  It identifies and throws a message.
 *                  It also gives the dump of all the currently used tags.
 *  Parameters    : filename - filename of function called from
 *                  line_no  - Line no from where the fn cal initiated
 *                  tag_in   - tag of the CMI
 *                  do_tag_check - boolean value which decides
 *                                  whether to check the tag or not.
 *  Changes       : None
 *  Returns       : STATUS result
 *
 ******************************************************************************/
STATUS CMIMemorySafeCheck(char* filename, ULONG line_no, MEMORY_TAG tag_in, BOOLEAN do_tag_check);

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
ULONG GetMemMgrRamSize(void);

MEMORY_MODULE FindModuleFromTaskId(UBYTE task_id);
ULONG GetModuleMemoryUsage(MEMORY_MODULE module);
ULONG GetModuleFreeMemory(MEMORY_MODULE module);
void IncrementModuleUsageCount(ULONG size, MEMORY_MODULE module);
void DecrementModuleUsageCount(ULONG size, MEMORY_MODULE module);
ULONG GetMemBlockHdrSize(void); /* CQ983184 */
    
#ifdef MEMORY_LEAK_ANALYSIS
    
void CMIMemoryTagLogs(ULONG chk_before_time_stamp);
    
#define PseudoMalloc(size) PseudoMalloc_Debug(size,__FILE__,__LINE__)
/*Main function prototypes*/
void *PseudoMalloc_Debug(size_t size, char* file_name, ULONG line_no);
#else 
void *PseudoMalloc (size_t size);
#endif/*#ifdef MEMORY_LEAK_ANALYSIS*/

void PseudoFree(void *ptr);
void *PseudoRealloc(void *oldptr, size_t size);

void *CORE_PseudoMallocInPartition(PARTITION_TAG partition_tag, size_t size);
void CORE_PseudoFreeInPartition(PARTITION_TAG partition_tag, void *ptr);

#endif /*(MEM_MAN_CMI_HEADER_INC)*/

