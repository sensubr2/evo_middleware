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

#endif         /* _MEMORYDEF_H_ */

