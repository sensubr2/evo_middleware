#ifndef  _MEMORYDEF_H_
#define  _MEMORYDEF_H_

#include "memman_api.h"
#ifdef CMCF_MEMMAN_USE_HEAP
#include "cmcf_heap.h"
#endif

/*!< \brief Macros to support Shared pool implementation */
#define ADD_POOL_USER(PH) {PH->ucount++;}        /*!< \brief add pool user */
#define REMOVE_POOL_USER(PH) {PH->ucount--;}     /*!< \brief remove pool user */
#define IS_SHARED_POOL(PH) (PH->ucount > 1U)     /*!< \brief check whether it is a shared pool */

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



#ifdef CMCF_MEMMAN_USE_HEAP /* Needed to use the HEAP Memory Manager */


/*!< \brief Handle on a memory pool. */
struct MEMMAN_API_MemoryPoolHandleTag
{
    /* CQ 1280947 */
    char name[MEMMAN_API_MAX_POOL_NAME_LEN]; /*!< \brief name of the pool */
    void *malloc_memory;                   /*!< \brief Pointer to the block if allocated within CMC-F */
    HEAP_PARTITION_HANDLE mem_pool_handle; /*!< \brief Handle to identify the pool */
};


#else

/*!< \brief Handle on a memory pool. */
struct MEMMAN_API_MemoryPoolHandleTag
{
    char     name[MEMMAN_API_MAX_POOL_NAME_LEN]; /*!< \brief name of the pool */
    uint8_t ucount;           /*!< \brief number of shared users to the pool */
    void    *userBaseAddr;    /*!< \brief base address */
    uint32_t maxSize;         /*!< \brief size of the pool */
    void    *partition_tag;   /*!< \brief pointer to the pool */
    void    *dynMemAddr;      /*!< \brief pointer to the memory allocated */
};

#endif  /* CMCF_MEMMAN_USE_HEAP */

/**
 * \brief definition of a data node for holding MEMORY_POOL information
 */
typedef struct MEMPOOL_NODE {
    MEMMAN_API_MemoryPoolHandle poolHandle; /*!< Memory pool data */
    struct MEMPOOL_NODE *next;              /*!< pointer to next node in the list */
}MEMPOOL_NODE;

#endif         /* _MEMORYDEF_H_ */

