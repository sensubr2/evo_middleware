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
*  Project Name        : Core 2.5
*  Task/Module Name    : Compacting Memory Manager
*  File Name           : api_cmm.h
*  Author              : Nick Howroyd
*  Originated          :
*
*  Description         :Main Application CMM header file.
*                      :See Tech Pubs 1134
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   vimaladhithank  $$Date:   Jul 18 2007 14:52:50  $
*
******************************************************************************/

#ifndef MEM_MAN_API_HEADER_INC
#define MEM_MAN_API_HEADER_INC

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/*! \file api_cmm.h
 *  \brief API for Memory Manager module.
 *
 *  Provides interfaces for the Memory Manager APIs.
 */

/*! \ingroup api_cmm_discard_defines
 * @{
 */
 
/*Discard level definitions*/
#define NO_DISCARD               (0)        /*!< Level representing no discarding of memory */
#define HIGH_DISCARD_PRIORITY    (5)        /*!< High priority discard level */
#define MED_DISCARD_PRIORITY    (10)        /*!< Medium priority discard level  */
#define LOW_DISCARD_PRIORITY    (15)        /*!< Low priority discard level  */
/*Return value definitions*/
#define MEMORY_DISCARDED (2)                /*!< Return value when memory is discarded */
/*! @}  */

/*! \ingroup api_cmm_state_defines
 * @{
 */

/*Block states*/
#define CMM_LOCKED      (0x40)
                /*!< State specifying block locked and therefore cannot be moved or discarded */
#define CMM_UNLOCKED    (0x80)
                /*!< State specifying lock unlocked and therefore be moved or discarded */
#define CMM_DISCARDED   (0xC0)   /*!< State specifying block has been discarded */
#define CMM_NOT_USED    (0x00)   /*!< State specifying presently unused block log */

/*! @}  */

/*! \ingroup api_cmm_typedefs
 * @{
 */

/*! \brief Reference  to a block of allocated memory. */
typedef void *MEMORY_TAG;    
/*! \brief Reference to a block of allocated partition. */
typedef void* PARTITION_TAG;

/* CQ870053 */
/*! \brief This enumeration holds the compaction control type enable/ disable/ enable with threshold*/
typedef enum _COMPACTION_CONTROL_TYPE_
{
	COMPACTION_CONTROL_TYPE_ENABLE = 0x00,
	COMPACTION_CONTROL_TYPE_DISABLE,
	COMPACTION_CONTROL_TYPE_ENABLE_WITH_THRESHOLD
} COMPACTION_CONTROL_TYPE;

/*! \brief This structure holds the compaction threshold */ 
typedef struct _COMPACTION_THRESHOLD_
{
	USHORT threshold; 
} COMPACTION_THRESHOLD;

/*! \brief This structure holds the compaction control parameters */ 
typedef struct _COMPACTION_CONTROL_INFO_
{
	COMPACTION_CONTROL_TYPE compaction_control_type; 
	union
	{
		COMPACTION_THRESHOLD *comp_ctrl_threshold;
	} compaction_control_params;
} COMPACTION_CONTROL_INFO;

/*! \brief This structure holds the free memory information */ 
typedef struct _MEMORY_INFO_
{
	size_t largest_free_block;
	UBYTE reserved_bytes[32];
} MEMORY_INFO;

/*! \brief This structure holds the compact memory manager statistics */ 
typedef struct cmm_stats
{
    UBYTE stat_detail;              /*!< Degree of stats detail*/
    size_t unfrag_memory;           /*!< Unfragmemted memory*/
    size_t total_free_memory;       /*!< Availble total free memory */
    size_t task_memory;             /*!< Allocated memory (DEBUG only!)*/
    size_t task_locked_memory;      /*!< Locked allocated memory (DEBUG only!)*/
    size_t task_blocks;             /*!< Number of blocks (DEBUG only!)*/
    size_t task_locked_blocks;      /*!< Number of locked blocks (DEBUG only!)*/
    size_t task_requests;           /*!< Number of requests (DEBUG only!)*/
    size_t task_releases;           /*!< Number of releases (DEBUG only!)*/
    size_t task_peak_memory_usage;  /*!< peak memory uasge (DEBUG only!)*/
    size_t task_largest_alloc_size; /*!< Largest Alloc size (DEBUG only!)*/

}CMM_STATS;
/*! @}  */

/*! \brief This structure holds the module memory statistics */
typedef struct module_mem_stats
{
    ULONG total_module_memory;           /*!< total module memory size */
    ULONG used_module_memory;            /*!< used module memory	size */
    ULONG free_module_memory;       	 /*!< free module memory size  */
}MODULE_MEM_STATS;
/*! @}  */

/*! \ingroup api_cmm_enums
 * @{
 */
/*! \brief This enumerated type lists the Memory modules */
typedef enum memory_module
{
    APP_AND_ENG_MODULE = 0,
    EIT_MODULE = 1,
    OFS_DSMCC_MODULE = 2,
    UNKNOWN_MODULE = 3
}MEMORY_MODULE;
/*! @}  */

typedef void* (*OVERRIDE_MEMMOVE) (void *dest, const void *src, size_t n);

/*! \ingroup api_cmm_functions
 * @{
 */

/*Function prototypes*/
/*******************************************************************************
 *
 *  Function Name : APIMemoryRequest
 *
 *******************************************************************************/
/*!
 *  \brief                  This function allocates a block of memory.
 *
 *  \param[out]             *p_tag                Pointer to the tag for referencing
 *                                                the memory block.
 *  \param[in]              discard               The discard level for the new 
 *                                                memory block.
 *  \param[in]              size                  The required size of the memory 
 *                                                block in bytes.
 *
 *  \return                 STATUS                OK          - Successful,
 *                                                ERROR       - Failure
 *
 *******************************************************************************/
#ifdef MEMORY_LEAK_ANALYSIS
#define APIMemoryRequest(p_tag,discard,size) APIMemoryRequest_Debug(p_tag,discard,size,__FILE__,__LINE__) 
/*Main function prototypes*/
STATUS APIMemoryRequest_Debug(MEMORY_TAG *p_tag, UBYTE discard, size_t size, char* file_name, ULONG line_no);
#else 
STATUS APIMemoryRequest(MEMORY_TAG *p_tag, UBYTE discard, size_t size);
#endif
/*******************************************************************************
 *
 *  Function Name : APIMemoryRelease
 *
 *******************************************************************************/
/*!
 *  \brief                  This function releases a memory block to free the
 *                          resources used by the block and its tag.
 *
 *  \param[in]              *tag                Pointer to the tag of the memory
 *                                              block to be released.
 *
 *  \return                 STATUS              OK
 *
 *******************************************************************************/
STATUS APIMemoryRelease(MEMORY_TAG *tag);
/*******************************************************************************
 *
 *  Function Name : APIMemoryLock
 *
 *******************************************************************************/
/*!
 *  \brief                  This function locks a memory block for access.
 *
 *  \param[in]              tag                 Tag of the memory block to be locked.
 *  \param[out]             **ptr               Pointer to a pointer to the start of
 *                                              the memory block.
 *
 *  \return                 STATUS              OK                   - Successful,
 *                                              MEMORY_DISCARDED     - Failure
 *  \sa                     api_cmm_discard_defines
 *
 *******************************************************************************/
STATUS APIMemoryLock(MEMORY_TAG tag, void **ptr);
/*******************************************************************************
 *
 *  Function Name : APIMemoryUnlock
 *
 *******************************************************************************/
/*!
 *  \brief                  This function unlocks a memory block after access. 
 *
 *  \param[in]              tag                 Tag of the memory block to be unocked.
 *
 *  \return                 STATUS              OK                   - Successful,
 *                                              MEMORY_DISCARDED     - Failure
 *  \sa                     api_cmm_discard_defines
 *
 *******************************************************************************/
STATUS APIMemoryUnlock(MEMORY_TAG tag);
/*******************************************************************************
 *
 *  Function Name : APIMemorySetDiscard
 *
 *******************************************************************************/
/*!
 *  \brief                  This function sets the discard level for a memory block.
 *
 *  \param[in]              tag                 Tag of the memory block whose discard
 *                                              level is to be set.
 *  \param[in]              discard             The required discard level for the
 *                                              memory block.
 *
 *  \return                 STATUS              OK                   - Successful,
 *                                              MEMORY_DISCARDED     - Failure
 *  \sa                     api_cmm_discard_defines
 *
 *******************************************************************************/
STATUS APIMemorySetDiscard(MEMORY_TAG tag, UBYTE discard);
/*******************************************************************************
 *
 *  Function Name : APIMemoryGetDiscard
 *
 *******************************************************************************/
/*!
 *  \brief                  This function gets the discard level for a memory block. 
 *
 *  \param[in]              tag                 Tag of the memory block whose discard
 *                                              level is required.
 *  \param[out]             *discard            Pointer to the discard level of the
 *                                              memory block.
 *
 *  \return                 STATUS              OK                   - Successful,
 *                                              MEMORY_DISCARDED     - Failure
 *  \sa                     api_cmm_discard_defines
 *
 *******************************************************************************/
STATUS APIMemoryGetDiscard(MEMORY_TAG tag, UBYTE *discard);
/*******************************************************************************
 *
 *  Function Name : APIMemoryBecomeOwner
 *
 *******************************************************************************/
/*!
 *  \brief                  This function transfers ownership of a memory block
 *                          to the task calling the function.
 *
 *  \param[in]              tag                 Tag of the memory block whose 
 *                                              ownership is to be transferred.
 *
 *  \return                 STATUS              OK                 - Successful,
 *                                              MEMORY_DISCARDED   - Failure
 *  \sa                     api_cmm_discard_defines
 *
 *******************************************************************************/
STATUS APIMemoryBecomeOwner(MEMORY_TAG tag);
/*******************************************************************************
 *
 *  Function Name : APIMemoryGetStats
 *
 *******************************************************************************/
/*!
 *  \brief                  This function accesses the statistics maintained by
 *                          the Memory Manager.
 *
 *  \param[out]             *cmm_stats          Pointer to the Memory Manager
 *                                              statistics.
 *
 *  \return                 STATUS              OK
 *
 *******************************************************************************/
STATUS APIMemoryGetStats(CMM_STATS *cmm_stats);
/*******************************************************************************
 *
 *  Function Name : APIGetTotalModuleMemory
 *
 *******************************************************************************/
/*!
 *  \brief                  This function allows the application to know the total
 *                          amount of CMM memory that can be dynamically allocated
 *                          to it through a call to APIPseudoMalloc. Within Core
 *                          the CMM Memory allocation is restricted. Each module
 *                          can be allocated a fixed amount of memory. Only the 
 *                          size of the memory is fixed.The physical address of 
 *                          the allocated memory is not restricted to a particular
 *                          area.
 *
 *  \param[in]              module              The module whose memory usage needs
 *                                              to be returned.
 *  \param[out]             *size               Pointer to memory where the total
 *                                              amount of CMM Memory 
 *                                              available for use is to be stored.
 *
 *  \return                 STATUS              OK                 - Successful,
 *                                              NOT_OK             - Failure
 *
 *******************************************************************************/
STATUS APIGetTotalModuleMemory(MEMORY_MODULE module, ULONG *size);

/*******************************************************************************
 *
 *  Function Name : APIModuleMemoryGetStats
 *
 *******************************************************************************/
/*!
 *  \brief                  Gets Module memory statistics which includes total,
 *							used and free size of the Module memory.
 *  \param[in]              IN  -> MEMORY_MODULE module
 *                          OUT -> MODULE_MEM_STATS *module_mem_stats
 *
 *  \return                 STATUS              OK                 - Successful,
 *                                              NOT_OK             - Failure
 *
 *******************************************************************************/

STATUS APIModuleMemoryGetStats(MEMORY_MODULE module, MODULE_MEM_STATS *module_mem_stats);

/* malloc() style memory implementation */
/*******************************************************************************
 *
 *  Function Name : APIMalloc
 *
 *******************************************************************************/
/*!
 *  \brief                  This function allocates a block of memory. 
 *
 *  \param[in]              size                Size of memory block required
 *                                              (in bytes).
 *
 *  \return                 Pointer to the start of the allocated
 *                          memory block                - Successful,
 *                          NULL                        - Failure
 *
 *******************************************************************************/
void *APIMalloc(size_t size);
/*******************************************************************************
 *
 *  Function Name : APIGetMallocBufferBase
 *
 *******************************************************************************/
/*!
 *  \brief                  This function returns the base address of malloc 
 *                          buffer. 
 *
 *
 *  \return                 Pointer to the start of the malloc base
 *
 *******************************************************************************/

void* APIGetMallocBufferBase(void);

/*******************************************************************************
 *
 *  Function Name : APIRealloc
 *
 *******************************************************************************/
/*!
 *  \brief                  This function reallocates (changes the size of) a
 *                          blockof memory previously allocated using the \ref
 *                          APIMallocfunction.
 *
 *  \param[in]              *ptr                Pointer to the start of the memory
 *                                              block to be reallocated.
 *  \param[in]              size                New size of memory block required
 *                                              (in bytes).
 *
 *  \return                 Pointer to the start of the allocated
 *                          memory block                - Successful,
 *                          NULL                        - Failure
 *
 *******************************************************************************/
void *APIRealloc(void *ptr, size_t size);
/*******************************************************************************
 *
 *  Function Name : APIFree
 *
 *******************************************************************************/
/*!
 *  \brief                  This function frees (deallocates) a block of memory
 *                          previously allocated using the \ref APIMalloc or 
 *                          \ref APIRealloc function.
 *
 *  \param[in]              *ptr                Pointer to the memory block to 
                                                be freed.
 *
 *  \return                 none
 *
 *******************************************************************************/
void APIFree(void *ptr);
/*******************************************************************************
 *
 *  Function Name : APIMemsize
 *
 *******************************************************************************/
/*!
 *  \brief                  This function returns the size of a block of memory
 *                          previously allocated using the \ref APIMalloc or \ref
 *                          APIRealloc function.
 *
 *  \param[in]              *ptr                Pointer to the memory block to
 *                                              be freed.
 *
 *  \return                 Size of the memory block in bytes
 *
 *******************************************************************************/
size_t APIMemsize( void *ptr );
/*******************************************************************************
 *
 *  Function Name : APIHeapGetTotalMemory
 *
 *******************************************************************************/
/*!
 *  \brief                  This function allows the application to know the total
 *                          amount of Heap memory that can be dynamically allocated
 *                          by a request to \ref APIMalloc.
 *
 *  \param[out]             *size               Pointer to memory where the total 
 *                                              amount of CMM Memory 
 *                                              available for use is to be stored.
 *
 *  \return                 none
 *
 *******************************************************************************/
void APIHeapGetTotalMemory(ULONG *size);
/*******************************************************************************
 *
 *  Function Name : APIHeapGetMemStats
 *
 *******************************************************************************/
/*!
 *  \brief                  This function allows the application to get the status
 *                          available and theat any particular time. The total free
 *                          memory currently available and the size of the largest
 *                          block of memory are given in this stats.
 *
 *  \param[out]             *current_free_mem     Pointer to location where the
 *                                                current free memory size has to
 *                                                be stored.
 *  \param[out]             *largest_block_size   Pointer to location where the 
 *                                                largest block size has to be stored.
 *
 *  \return                 none
 *
 *******************************************************************************/
void APIHeapGetMemStats(ULONG *current_free_mem, ULONG *largest_block_size);

/* WARNING :The temporary functionality below has a high overhead of BLOCK_LOG_SIZE + TAG_SIZE bytes and
 and prevents effective compaction!
 Therefore it should only be used if the replacement of existing dynamic memory calls would prove difficult.*/

/*******************************************************************************
 *
 *  Function Name : APIPseudoMalloc
 *
 *******************************************************************************/
/*!
 *  \brief                  This function allocates a chunk of memory for the
 *                          specified size from CMM (Compacting Memory Manager).
 *                          Though it is using CMM for allocation, the compaction
 *                          will not happen since it never unlocks the memory.
 *
 *  \param[in]              size                The size of the memory block to be
 *                                              allocated.
 *
 *  \return                 The start address of data block (4 bytes offset
 *                          from the allocated block)      - Successful,
 *                          NULL                           - Failure
 *
 *******************************************************************************/
#ifdef MEMORY_LEAK_ANALYSIS
#define APIPseudoMalloc(size) APIPseudoMalloc_Debug(size,__FILE__,__LINE__) 
    /*Main function prototypes*/
    void *APIPseudoMalloc_Debug(size_t size, char* file_name, ULONG line_no);
#else 
    void *APIPseudoMalloc(size_t size);
#endif
/*******************************************************************************
 *
 *  Function Name : APIPseudoRealloc
 *
 *******************************************************************************/
/*!
 *  \brief                  This function re-allocates a chunk of memory for the
 *                          specified size from CMM (Compacting Memory Manager).
 *                          Though it is using CMM for reallocation, the compaction
 *                          will not happenin this case once the memory is locked
 *                          since it will never unlock the memory.
 *
 *  \param[in]              *ptr                The start address of the data block
 *                                              which is to be reallocated.
 *  \param[in]              size                The size of the new memory block to
 *                                              be allocated
 *
 *  \return                 The start address of data block (4 bytes offset
 *                          from the allocated block)      - Successful,
 *                          NULL                           - Failure
 *
 *******************************************************************************/
void *APIPseudoRealloc(void *ptr, size_t size);
/*******************************************************************************
 *
 *  Function Name : APIPseudoFree
 *
 *******************************************************************************/
/*!
 *  \brief                  This function frees the chunk of memory which was
 *                          allocated by either \ref APIPseudoMalloc or \ref
 *                          APIPseudoRealloc.
 *
 *  \param[in]              *ptr                Pointer to the buffer to be freed.
 *
 *  \return                 none
 *
 *******************************************************************************/
void APIPseudoFree(void *ptr);
/*******************************************************************************
 *
 *  Function Name   : APIPartitionRequest
 *
 *******************************************************************************/
/*!
 *  \brief                  This function initializes the partition table inforamtion.
 *                          All the global information that is pertaining to memory
 *                          blocks will exist in this partition control block.
 *
 *  \param[out]             *p_tag              Pointer to the tag for referencing
 *                                              the partition block.
 *  \param[in]              size                The required size of the partition
 *                                              block in bytes.
 *  \param[in]              *base_addr          Pointer to the base address of the
 *                                              partition array.
 *
 *  \return                 STATUS              OK or CURRENTLY_NOT_SUPPORTED
 *
 *******************************************************************************/
STATUS APIPartitionRequest(PARTITION_TAG *p_tag, size_t  size, void *base_addr);
/*******************************************************************************
 *
 *  Function Name   : APIPartitionRequestWithBaseAlignment
 *
 *******************************************************************************/
/*!
 *  \brief                  This function initializes the partition table inforamtion.
 *                          All the global information that is pertaining to memory
 *                          blocks will exist in this partition control block, and ensures
 *                          the start address of memory block is multiple of baseAlignment.
 *
 *  \param[out]             *p_tag              Pointer to the tag for referencing
 *                                              the partition block.
 *  \param[in]              size                The required size of the partition
 *                                              block in bytes.
 *  \param[in]              *base_addr          Pointer to the base address of the
 *                                              partition array.
 *  \param[in]              baseAlignment       Start address of memory block should be
 *                                              moultiple of baseAlignment.
 *
 *  \return                 STATUS              OK or CURRENTLY_NOT_SUPPORTED
 *
 *******************************************************************************/
STATUS APIPartitionRequestWithBaseAlignment(PARTITION_TAG *p_tag, size_t  size, void *base_addr, size_t baseAlignment);

/*******************************************************************************
 *
 *  Function Name   : APIPartitionOverrideMemmove
 *  Description     : Overrides memmove function used for 
 *					  Compaction with client move function
 *
 *  Parameters      : p_tag	- partition tag
 *					  override_memmove	- client move function
 *  Returns         : OK / NOT_OK 
 *
 ******************************************************************************/
 /* CAUTION 		: Application should call this API immediately after 
 *					  partition creation 
 ******************************************************************************/
STATUS APIPartitionOverrideMemmove(PARTITION_TAG p_tag,OVERRIDE_MEMMOVE override_memmove);


/* CQ870053:Sushi Bar navigation is not smooth under both categories and Subcategories after performing Wrap around */
/*******************************************************************************
 *
 *  Function Name : APIPartitionBackgroundCompactionControl
 *
 *******************************************************************************/
/*!
 *  \brief                  To disable or enable the partition from compaction
 *
 *  \param[in]            partition_tag        		    The tag of the partition to be enabled or disabled
 *                             compaction_control_info       compaction control parameters
 *  \return                 STATUS             		    OK or NOT_OK
 *ss
 *******************************************************************************/
STATUS APIPartitionBackgroundCompactionControl (PARTITION_TAG partition_tag, COMPACTION_CONTROL_INFO compaction_control_info);

/*******************************************************************************
 *
 *  Function Name : APIPartitionRelease
 *
 *******************************************************************************/
/*!
 *  \brief                  This function Releases the partition table information.
 *
 *  \param[in]              p_tag               The tag of the partition block to
 *                                              be released.
 *
 *  \return                 STATUS              OK or ERROR
 *
 *******************************************************************************/
STATUS APIPartitionRelease(PARTITION_TAG p_tag);
/*******************************************************************************
 *
 *  Function Name : APIMemoryRequestInPartition
 *
 *******************************************************************************/
/*!
 *  \brief                  This function allocates a memory block within a 
 *                          partition.
 *
 *  \param[in]              p_tag               The tag of the partition block.
 *  \param[out]             *m_tag              Pointer to the tag for referencing
 *                                              the memory block.
 *  \param[in]              discard             The discard level for the new memory
 *                                              block.
 *  \param[in]              size                The required size of the memory
 *                                              block in bytes.
 *
 *  \return                 STATUS              OK
 *
 *******************************************************************************/
STATUS APIMemoryRequestInPartition(PARTITION_TAG p_tag,  MEMORY_TAG *m_tag, UBYTE   discard,  size_t  size);
/*******************************************************************************
 *
 *  Function Name : APIMemoryReleaseInPartition
 *
 *******************************************************************************/
/*!
 *  \brief                  This function releases a memory block within a partition.
 *
 *  \param[in]              p_tag               The tag of the partition block.
 *  \param[in]              m_tag               The tag for memory block to be 
 *                                              released.
 *
 *  \return                 STATUS              OK
 *
 *******************************************************************************/
STATUS APIMemoryReleaseInPartition(PARTITION_TAG p_tag,  MEMORY_TAG m_tag);
/*******************************************************************************
 *
 *  Function Name : APIGetUnfragSizeInPartition
 *
 *******************************************************************************/
/*!
 *  \brief                  This function retrieves the unfragmented size of the
 *                          partition
 *
 *  \param[in]              p_tag               The tag of the partition block.
 *
 *  \return                 Unfragmented size of the partition - Success
 *
 *******************************************************************************/
ULONG APIGetUnfragSizeInPartition(PARTITION_TAG p_tag);
/*******************************************************************************
 *
 *  Function Name   : APIDiscardInPartition
 *
 *******************************************************************************/
/*!
 *  \brief                  This function Discards appropriate block in partition.
 *
 *  \param[in]              *p_tag              Pointer to the tag of the partition
 *                                              block.
 *  \param[in]              request_size        The required size of the partition
 *                                              block in bytes.
 *  \param[in]              request_discard     The discard level for the partition
 *                                              block.
 *
 *  \return                 BOOLEAN             TRUE or FALSE
 *
 *******************************************************************************/
BOOLEAN APIDiscardInPartition(PARTITION_TAG *p_tag,  size_t request_size, UBYTE request_discard);
/*******************************************************************************
 *
 *  Function Name   : APIMemoryLockInPartition
 *
 *******************************************************************************/
/*!
 *  \brief                  This function Locks appropriate block in partition,
 *                          preventing its discard and movement.
 *
 *  \param[in]              p_tag               The tag of the partition block.
 *  \param[in]              tag_in              The tag of the specified memory
 *                                              block in partition.
 *  \param[out]             **point             Pointer to beginning of the block.
 *
 *  \return                 STATUS              OK or MEMORY_DISCARDED
 *  \sa                     api_cmm_discard_defines
 *
 *******************************************************************************/
STATUS APIMemoryLockInPartition(PARTITION_TAG p_tag, MEMORY_TAG tag_in, void **point);
/*******************************************************************************
 *
 *  Function Name   : APIMemoryUnlockInPartition
 *
 *******************************************************************************/
/*!
 *  \brief                  This function unlocks block in partition thereby 
 *                          allowing effective compaction and efficient requests
 *                          by permitting block movement and discarding.
 *
 *  \param[in]              p_tag               The tag of the partition block.
 *  \param[in]              tag_in              The tag of the specified memory
 *                                              block in the partition.
 *
 *  \return                 STATUS              OK or MEMORY_DISCARDED
 *  \sa                     api_cmm_discard_defines
 *
 *******************************************************************************/
STATUS APIMemoryUnlockInPartition( PARTITION_TAG p_tag, MEMORY_TAG tag_in);
/*******************************************************************************
 *
 *  Function Name   : APIMemoryGetStatsInPartition
 *
 *******************************************************************************/
/*!
 *  \brief                  This function accesses the statistics in partition
 *                          maintained by the Memory Manager.
 *
 *  \param[in]              p_tag               The tag of the partition block.
 *  \param[out]             *cmm_stats          Pointer to the Memory Manager
 *                                              statistics.
 *
 *  \return                 STATUS              OK
 *
 *******************************************************************************/
STATUS APIMemoryGetStatsInPartition(PARTITION_TAG p_tag, CMM_STATS *cmm_stats);
/*******************************************************************************
 *
 *  Function Name   : APIPseudoMallocInPartition
 *
 *******************************************************************************/
/*!
 *  \brief                  This function allocates a chunk of memory in partition
 *                          for the specified size from CMM.Though it is using CMM
 *                          for allocation, the compaction will not happen since
 *                          it never unlocks the memory.
 *
 *  \param[in]              p_tag               The tag of the partition block.
 *  \param[in]              size                The size of the memory block to
 *                                              be allocated.
 *
 *  \return                 The start address of data block (4 bytes offset
 *                          from the allocated block)  - Successful,
 *                          NULL                       - Failure
 *
 *******************************************************************************/
void *APIPseudoMallocInPartition(PARTITION_TAG p_tag, size_t size);
/*******************************************************************************
 *
 *  Function Name   : APIPseudoFreeInPartition
 *
 *******************************************************************************/
/*!
 *  \brief                  This function frees the chunk of memory in partition
 *                          which was allocated by either 
 *                          \ref APIPseudoMallocInPartition or
 *                          \ref APIPseudoReallocInPartition.
 *
 *  \param[in]              p_tag               The tag of the partition block.
 *  \param[in]              *base_address       The required size of the partition
 *                                              block in bytes.
 *
 *  \return                 none
 *
 *******************************************************************************/
void APIPseudoFreeInPartition(PARTITION_TAG p_tag, void *base_address);
/*******************************************************************************
 *
 *  Function Name   : APIPseudoReallocInPartition
 *
 *******************************************************************************/
/*!
 *  \brief                  This function re-allocates a chunk of memory in 
 *                          partition for the specified size from CMM (Compacting
 *                          Memory Manager).Though it is using CMM for reallocation,
 *                          the compaction will not happen in this case once the
 *                          memory is locked since it will never unlock the memory.
 *
 *  \param[in]              p_tag               The tag of the partition block.
 *  \param[in]              *oldptr             The start address of the data 
 *                                              block in partition which is to be reallocated.
 *  \param[in]              size                The size of the memory block to be allocated.
 *
 *  \return                 The start address of data block (4 bytes offset
 *                          from the allocated block)   - Successful,
 *                          NULL                        - Failure
 *
 *******************************************************************************/
void *APIPseudoReallocInPartition(PARTITION_TAG p_tag, void *oldptr, size_t size);

/*******************************************************************************
 *
 *  Function Name   : APIGetLargestFreeMemoryInPartition
 *
 *******************************************************************************/
/*!
 *  \brief                  This function gives the largest free memory block size in a partition
 *
 *  \param[in]              p_tag               The tag of the partition block
 *  \param[out]              free_memory_info      Pointer to the memory info
 *
 *  \return                 OK/ILLEGAL_PARAMETER
 *
 *******************************************************************************/
STATUS APIGetLargestFreeMemoryInPartition (PARTITION_TAG p_tag, MEMORY_INFO *free_memory_info);

/*******************************************************************************
 *
 *  Function Name   : APIGetLargestFreeMemory
 *
 *******************************************************************************/
/*!
 *  \brief                  This function gives the largest free CMI memory block size
 *
 *  \param[out]              free_memory_info      Pointer to the memory info
 *
 *  \return                 OK/ILLEGAL_PARAMETER
 *
 *******************************************************************************/
STATUS APIGetLargestFreeMemory (MEMORY_INFO *free_memory_info);
/*! @}  */
#ifdef __cplusplus
}
#endif /* __cplusplus */


#endif /*(MEM_MAN_API_HEADER_INC)*/


