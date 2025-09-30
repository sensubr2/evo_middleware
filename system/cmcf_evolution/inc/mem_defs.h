#ifndef  _MEMORYDEF_H_
#define  _MEMORYDEF_H_

#include "memman_api.h"
#include "cmcf_heap.h"
#ifdef ENABLE_MEMORY_CHECKER
#include "mem_check.h"
#endif


/*!< \brief Macros to support Shared pool implementation */
#define ADD_POOL_USER(PH) {PH->ucount++;}        /*!< \brief add pool user */
#define REMOVE_POOL_USER(PH) {PH->ucount--;}     /*!< \brief remove pool user */
#define IS_SHARED_POOL(PH) (PH->ucount > 1U)     /*!< \brief check whether it is a shared pool */
#define PNAME(P)             (((P) != NULL) ? (P)->name : "<null>")
#define MHW_OFFSET_OF(field, type_struct) \
 /*lint -e(413) */ /*lint -e(545) */\
  ((ptrdiff_t) ((uint8_t *)(&(((type_struct *)NULL)->field)) - ((uint8_t *)NULL)))

/*!< \brief linkable inherited from by each free list object */
typedef struct Linkable
{
    struct Linkable *next;
} LINKABLE;

/*!< \brief Freelist */
typedef struct FreeList
{
    void (* Push)(struct FreeList *self, void *linkable);
    void * (* Pop)(struct FreeList *self);
    LINKABLE *top;
    uint16_t item_count;
} FREE_LIST;

/*!< \brief Handle on a memory pool. */
struct MEMMAN_API_MemoryPoolHandleTag
{
    /* CQ 1280947 */
    char name[MEMMAN_API_MAX_POOL_NAME_LEN]; /*!< \brief name of the pool */
    void *malloc_memory;                   /*!< \brief Pointer to the block if allocated within CMC-F */
    HEAP_PARTITION_HANDLE mem_pool_handle; /*!< \brief Handle to identify the pool */
#ifdef ENABLE_MEMORY_CHECKER
    uint32_t mem_leak_monitor_fag;    /*!< \brief will be set for the period in which monitoring needs to be done */
    uint32_t poolSize;      /*!< \brief Size of this Pool */
    uint32_t allocatedSize; /*!< \brief Used to track the total allocated memory. Varies per Memman Call */
    SYSTEMUTIL_THR_Mutex_t memCheckMutex;   /*!< \brief Protection for the RBTree and other related info */
    MEM_CHECK_LL_NODE *first;
#endif
};

/**
 * \brief definition of a data node for holding MEMORY_POOL information
 */
typedef struct MEMPOOL_NODE {
    MEMMAN_API_MemoryPoolHandle poolHandle; /*!< Memory pool data */
    struct MEMPOOL_NODE *next;              /*!< pointer to next node in the list */
}MEMPOOL_NODE;

typedef struct _AllocatorFrame AllocatorFrame;
struct _AllocatorFrame
{
#ifdef MEMMAN_LOG_BACKTRACE_IN_FRAMES
#ifdef MEMMAN_FORCE_ALLOC_DEBUG
    Backtrace* bt;
#endif
#endif
    AllocatorFrame *next;              /* The address of the next frames */
    uint32_t firstFreeIndex;           /* The index of the first free bloc */
    uint32_t allocatedCount;           /* The number of allocated blocs */
#ifdef MEMMAN_USE_BMP
    uint8_t *bitmap;
#endif                                 /* MEMMAN_USE_BMP */
    uint8_t data[1];
};

struct MEMMAN_API_AllocatorTag
{
#ifdef DEBUG_MEMORY_BLOCK_OWNER
    const char *file;
#endif                                /* DEBUG_MEMORY_BLOCK_OWNER */

    AllocatorFrame *firstFrame;
    AllocatorFrame *firstFreeFrame;

    uint32_t elemSize;
    uint32_t elemNumber;
    uint32_t numberIncrement;
};

#endif         /* _MEMORYDEF_H_ */

