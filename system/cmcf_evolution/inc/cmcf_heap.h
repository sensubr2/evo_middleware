#ifndef  CMCF_HEAP_H_
#define  CMCF_HEAP_H_

#include "type.h"
#include "systemutil_thread.h"

/* Defined picked from MEMMAN */
#define HEAP_MAX_PARTITIONS MEMMAN_API_NB_POOL_MAX

/* Constants for bucket allocation */

#define HEAP_FIRST_BUCKET    (1)
#define HEAP_SECOND_BUCKET   (2)
#define HEAP_LAST_BUCKET     (14)

#define HEAP_BUCKET_FULL     (0xFFFFFFFF)
#define HEAP_BUCKET_EMPTY    (0x00000000)

#ifdef HEAP_DEBUG
/*
    This is for debug memsets (IE setting
    allocated/deallocated memory to known values)
*/
#define HEAP_MEMORY_EMPTY       0xfa
#define HEAP_MEMORY_ALLOCATED   0xdd
#define HEAP_MEMORY_DELETED     0xee


#endif

typedef void* HEAP_PARTITION_HANDLE;

/* Used by bucket heap implementation */
typedef struct heap_sub_block
{
    struct heap_sub_block* previous;
    struct heap_sub_block* next;
    uint32_t  block_mask;
} HEAP_SUB_BLOCK;

/* Memory Header */
typedef struct heap_mem_header
{
    struct heap_mem_header *next_m_head;
    size_t size;
} HEAP_MEM_HEADER;

typedef struct heap_partition_tag{
    uint8_t  ucount;           /*!< \brief number of shared users to the pool */
    uint32_t maxSize;          /*!< \brief size of the pool */
    void *malloc_buffer_base;  /*!< \brief Pointer to the base of the block */
    void *malloc_buffer_top;   /*!< \brief Pointer to the top of the block */

    /* Head of list for free blocks in heap. */
    HEAP_MEM_HEADER *malloc_free_list;

    /* For bucket heap implementation */
    HEAP_SUB_BLOCK* bucket_list[HEAP_LAST_BUCKET - HEAP_FIRST_BUCKET + 2];   /* List of buckets */
    SYSTEMUTIL_THR_Mutex_t mutex;/*!< \brief mutex to lock/unlock the pool */
}HEAP_PARTITION_TAG;

typedef struct HEAP_partition_node
{
    HEAP_PARTITION_TAG tag;
    BOOLEAN is_used;
}HEAP_PARTITION_NODE;

typedef enum heap_status
{
    HEAP_STATUS_OK = 0,
    HEAP_STATUS_FAILED = 1,
    HEAP_STATUS_INVALID_PARAM = 2,
    HEAP_STATUS_NO_MORE_MEMORY = 3
}HEAP_STATUS;

HEAP_STATUS HEAP_Create_Partition(void *baseAddr,
                                       uint32_t maxSize,
                                       HEAP_PARTITION_HANDLE *partition_handle);
HEAP_STATUS HEAP_Destroy_Partition(HEAP_PARTITION_HANDLE partition_handle);
void *HEAP_Alloc(HEAP_PARTITION_HANDLE partition_handle, uint32_t size);
void* HEAP_Realloc(HEAP_PARTITION_HANDLE partition_handle,
                      void *old_ptr, uint32_t askedSize);
void* HEAP_Calloc(HEAP_PARTITION_HANDLE partition_handle,
                     uint32_t nbelem, uint32_t size);
HEAP_STATUS HEAP_Free(HEAP_PARTITION_HANDLE partition_handle,
                           void* ptr);
uint32_t HEAP_GetHeaderSize(void);
uint32_t MemGetMemorySize(MEMMAN_API_MemoryPoolHandle* pool,
                          MEMMAN_API_MemInfo info_type);
uint32_t Heap_GetFreeSize(HEAP_PARTITION_HANDLE partition_handle);


#endif   /*CMCF_HEAP_H_*/

