#ifdef ENABLE_RAM_ANALYSIS
#define ENABLE_MEMORY_POOL_HANDLE_INFO
#endif
/*****************************************************************************
*  Copyright (c) 1998  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : Memory Manager (heap)
*  File Name           : cmcf_heap.c
*  Author              : Madhusudhan Nagaraju
*  Originated          : Borrowed from Core Heap Implementation.
*
*  Description         : A simple "flat" heap implementation.
*                      :
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e553 */
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include "stdbool.h"

#include "memman_api.h"
#include "mem_defs.h"

/* Intermodule includes */
#include "systemutil_thread.h"
#include "diag_log.h"

#include "cmcf_heap.h"

#ifdef ENABLE_MEMORY_CHECKER
#include "mem_check.h"
#endif


/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e553 */


/* Macros to simply do some pointer arithmatic */
#define HEAP_MEM_ADDPTR(p, offset) ((HEAP_MEM_HEADER *)((void **)(p) + (offset)))
#define HEAP_MEM_SUBPTR(p, offset) ((HEAP_MEM_HEADER *)((void **)(p) - (offset)))

#define HEAP_TRAVERSE_POSITIVE_DIRECTION (1U)
#define HEAP_TRAVERSE_NEGATIVE_DIRECTION (2U)


#ifndef HEAP_ALIGNMENT
#define HEAP_ALIGNMENT   (sizeof(uintptr_t))
#endif

static HEAP_PARTITION_NODE f_partition_list[HEAP_MAX_PARTITIONS];


/* Rounds 'a' up to the nearest HEAP_ALIGNMENT byte boundery */
/* ULive01302596 - Adding Linux compatible hexconverter for converting *.cfg files to *.h */
#define HEAP_MEM_ALIGNED(a)  ( ((uintptr_t)a % HEAP_ALIGNMENT == 0)? (uintptr_t)a : (uintptr_t)a + (HEAP_ALIGNMENT - ((uintptr_t)a % HEAP_ALIGNMENT)) )
extern uint8_t f_memman_logging_id;

static void HeapIntialise(HEAP_PARTITION_TAG *tag);
static HEAP_MEM_HEADER* FindBestPrevFreeSlot(size_t requested_blocks,HEAP_PARTITION_TAG *tag);
static void *HeapMalloc(size_t size,HEAP_PARTITION_TAG *tag);
static BOOLEAN ValidateHeaderSpace(HEAP_MEM_HEADER* ptr,HEAP_PARTITION_TAG *tag);
static HEAP_MEM_HEADER* ValidateDataSpace(HEAP_MEM_HEADER* HEAP_mem_header, HEAP_MEM_HEADER* neighbouring_free,HEAP_PARTITION_TAG *tag);
static HEAP_MEM_HEADER* GetNeighbouringFreeSlot(HEAP_MEM_HEADER* mem_header,HEAP_PARTITION_TAG *tag);
static void HeapFree(void *memblock,HEAP_PARTITION_TAG *tag);
static size_t HeapMemsize(void *memblock);
static void* BucketMalloc(uint32_t bucket,HEAP_PARTITION_TAG *tag);
static uint32_t FindBucketForPointer(void *ptr, HEAP_PARTITION_TAG *tag, BOOLEAN kill_on_find);
static size_t HeapMemSize(void* ptr, HEAP_PARTITION_TAG *tag);
static HEAP_PARTITION_NODE *GetPartitionNode(void);
static HEAP_STATUS FreePartitonNode(HEAP_PARTITION_NODE *node);
static HEAP_STATUS InitialisePartitionTag(HEAP_PARTITION_TAG *tag,
                                            void *baseAddr,
                                            uint32_t maxSize);

static void*  GetMemoryFromBuckets(uint32_t size,
                                   uint32_t start_bucket,
                                   uint32_t end_bucket,
                                   uint32_t direction,
                                   HEAP_PARTITION_TAG *tag);

#if defined(HEAP_DEBUG) || defined(ENABLE_MEMORY_POOL_HANDLE_INFO) || defined(ENABLE_MEMORY_CHECKER)
static void HeapGetMemStats(uint32_t *current_free_mem, uint32_t *largest_block_size,HEAP_PARTITION_TAG *tag);
#endif /* defined(HEAP_DEBUG) || defined(ENABLE_MEMORY_POOL_HANDLE_INFO) */
/*******************************************************************************
 *
 *  Function Name : HeapIntialise
 *
 *  Description   : Internal routine to initialise heap memory pool, fills memory
 *                  with tag value 0x0FA and creates a free-list entry for all
 *                  available memory.
 *
 *  Parameters    : None
 *
 *  Changes       : Unused memory to HEAP_MEMORY_EMPTY.  malloc_free_list set to first entry.
 *
 *  Returns       : None
 *
 ******************************************************************************/
static void HeapIntialise(HEAP_PARTITION_TAG *tag)
{
    USHORT i;
    HEAP_MEM_HEADER* free_block = (HEAP_MEM_HEADER*)(HEAP_MEM_ALIGNED(tag->malloc_buffer_base));
    size_t size = ((tag->maxSize)/ (size_t)sizeof(void *));

#ifdef HEAP_DEBUG
    memset(tag->malloc_buffer_base, HEAP_MEMORY_EMPTY, tag->maxSize);
#endif

    /* Set up first HEAP_MEM_HEADER for first free block */
    free_block->next_m_head = free_block;
    free_block->size = size;
    tag->malloc_free_list = free_block;

    /* Bucket initialisation. */
    for (i = HEAP_FIRST_BUCKET ; i <= HEAP_LAST_BUCKET; i++)
    {
       tag->bucket_list[i - HEAP_FIRST_BUCKET] = NULL;
    }
}


/*******************************************************************************
 *
 *  Function Name : FindBestPrevFreeSlot
 *
 *  Description   : Attempts to find the slot which best fits the allocation we
 *                  require.  The return value is a pointer to the most previous
 *                  slot.
 *
 *  Parameters    : requested_blocks - Size in blocks (1 block = 4 bytes)
 *
 *  Changes       : Nothing
 *
 *  Returns       : Either a NULL when there is no free memory, or a pointer to
 *                  to memory slot PREVIOUS to the best fit (used by caller for
 *                  list maintainence)
 *
 ******************************************************************************/
static HEAP_MEM_HEADER* FindBestPrevFreeSlot(size_t requested_blocks,HEAP_PARTITION_TAG *tag)
{
    HEAP_MEM_HEADER *next_slot;
    HEAP_MEM_HEADER *best_prev_free_slot = NULL;
    HEAP_MEM_HEADER *current_slot = tag->malloc_free_list;
    size_t bestsize = (size_t)-1;

    do
    {
        next_slot = current_slot->next_m_head;

        /* If free block is larger than we require and is smaller than the last 'fit' */
        if ((next_slot->size >= requested_blocks)
            && (next_slot->size < bestsize))
        {
            best_prev_free_slot = current_slot;
            bestsize = next_slot->size;

            if (bestsize == requested_blocks)
            {
                break;  /* Found exact fit */
            }
        }
        current_slot = current_slot->next_m_head; /* Move to next */
    } while (current_slot != tag->malloc_free_list);

    return best_prev_free_slot;
}


/*******************************************************************************
 *
 *  Function Name : HeapMalloc (Formally APIMalloc)
 *
 *  Description   : Attempt to allocate 'size' bytes of memory from the heap and
 *                  return a pointer to it.
 *
 *  Parameters    : size - Size in bytes of memory pool to allocate.
 *
 *  Changes       : Free memory list
 *
 *  Returns       : Either a NULL on failiure, or a valid void * pointer to
 *                  new memory object
 *
 ******************************************************************************/
static void *HeapMalloc(size_t size,HEAP_PARTITION_TAG *tag)
{
    void *requested_memory;
    HEAP_MEM_HEADER *best_free_slot;
    HEAP_MEM_HEADER *best_prev_free_slot;
    HEAP_MEM_HEADER *requested_header = NULL;
    size_t requested_blocks;

    size = HEAP_MEM_ALIGNED(size);
    requested_blocks = ((size + sizeof(HEAP_MEM_HEADER) + sizeof(void *) - 1) / sizeof(void *));

    /* Find free block previous to the best fit */
    best_prev_free_slot = FindBestPrevFreeSlot(requested_blocks,tag);

    if (best_prev_free_slot != NULL)
    {
        /* Free block found.  Remove it from free block list and update neighbouring blocks */
        best_free_slot = best_prev_free_slot->next_m_head;

        if (best_free_slot->size <= (requested_blocks + ((size_t)sizeof(HEAP_MEM_HEADER) - 1) / (size_t)sizeof(void *)))
        {
            /*
                Best fit block is a more or less exact fit.  we will have to remove it completely from
                the free block list which involves updating the previous free block
            */
            if (best_free_slot == best_free_slot->next_m_head)
            {
                return (NULL);  /* Do not remove last free block*/
            }

            requested_blocks = best_free_slot->size;
            best_prev_free_slot->next_m_head = best_free_slot->next_m_head; /* remove selected block from free list */
            requested_header = best_free_slot;
        }
        else
        {
            /*
                Selected block is bigger than our request.  So, reduce selected block by the size
                of our request, and set the new used area to (free block + size).  No other blocks
                have to be updated
            */
            best_free_slot->size -= requested_blocks;
            requested_header = HEAP_MEM_ADDPTR(best_free_slot, best_free_slot->size);
        }

        /* For new block, set its new memory header in its new position */
        requested_header->size = requested_blocks;
        requested_header->next_m_head = NULL;
        tag->malloc_free_list = best_prev_free_slot;
    }

    if (requested_header != NULL)
    {
        /* Mangle pointer as it points to HEAP_MEM_HEADER (i.e move offset += sizeof(HEAP_MEM_HEADER)) */
        requested_memory = (void *)HEAP_MEM_ADDPTR(requested_header, (sizeof(HEAP_MEM_HEADER) / sizeof(void *)));

#ifdef HEAP_DEBUG
        memset(requested_memory, HEAP_MEMORY_ALLOCATED, (size_t)size);
#endif

    }
    else
    {
        requested_memory = NULL;
    }

    return requested_memory;
}


/*******************************************************************************
 *
 *  Function Name : ValidateHeaderSpace
 *
 *  Description   : Check validity HEAP_MEM_HEADER pointer
 *
 *  Parameters    : ptr - Pointer to HEAP_MEM_HEADER struct.
 *
 *  Changes       : Nothing
 *
 *  Returns       : TRUE if valid, FALSE otherwise
 *
 ******************************************************************************/
static BOOLEAN ValidateHeaderSpace(HEAP_MEM_HEADER* ptr,HEAP_PARTITION_TAG *tag)
{
    BOOLEAN result = TRUE;

    if ((ptr < (HEAP_MEM_HEADER *)(tag->malloc_buffer_base)) ||
        (ptr >= (HEAP_MEM_HEADER *)(tag->malloc_buffer_top)))
    {
        /* Address supplied is not in heap space */
        result = FALSE;
    }

    return result;
}


/*******************************************************************************
 *
 *  Function Name : ValidateDataSpace
 *
 *  Description   : Check validity of the data space of data allocated with
 *                  HEAPHeapMalloc.  Performs the following checks against
 *                  'mem_header' and its next free block.
 *
 *  Parameters    : mem_header - Pointer to HEAP_MEM_HEADER structure representing memory
 *                  allocated with HeapMalloc
 *                  neighbouring_free - Free block before this block.  Use
 *                  GetNeighbouringFreeSlot().
 *
 *  Changes       : Nothing
 *
 *  Returns       : Pointer to the end of the data of block represented by mem_header
 *
 ******************************************************************************/
static HEAP_MEM_HEADER* ValidateDataSpace(HEAP_MEM_HEADER* mem_header,
                                             HEAP_MEM_HEADER* neighbouring_free,
                                             HEAP_PARTITION_TAG *tag)
{
    HEAP_MEM_HEADER* memblock_end;

    memblock_end = HEAP_MEM_ADDPTR(mem_header, mem_header->size);

    if (memblock_end > (HEAP_MEM_HEADER *)(tag->malloc_buffer_top))
    {
        /* The block extends beyond the heap space.  Shouldnt really happen, ignore */
        memblock_end = NULL;
    }
    else
    {

        /*
            Perform some more basic checks on the pointer, IE check it doesnt
            extend into the next free block etc
        */
        if (mem_header < neighbouring_free) /* Must point to the rightmost free block. */
        {
            if (memblock_end > neighbouring_free->next_m_head)
            {
                /* The section extends into the next free area (i.e, right of block we free). Invalid */
                 memblock_end = NULL;
            }
        }
        else if (mem_header > neighbouring_free)  /* Free block is left of this block */
        {
            if ((neighbouring_free < neighbouring_free->next_m_head)
                && (memblock_end > neighbouring_free->next_m_head))
            {
                /* The section extends into the next free area (to the right). Ignore */
                memblock_end = NULL;
            }
        }
        else
        {
            /*
                mem_header is equal to neighbouring_free; but this is
                impossible since neighbouring_free marks a free zone.
            */
            memblock_end = NULL;
        }
    }

    return memblock_end;
}

/*******************************************************************************
 *
 *  Function Name : GetNeighbouringFreeSlot
 *
 *  Description   : Returns previous *free* slot to slot represented by mem_header,
 *                  however, as the free memory list is a circular list, this could
 *                  also be to the logical right of the slot.
 *
 *  Parameters    : mem_header - Pointer to HEAP_MEM_HEADER structure representing memory
 *                  allocated with HeapMalloc
 *
 *  Changes       : Nothing
 *
 *  Returns       : Pointer to the end of the data of block represented by mem_header
 *
 ******************************************************************************/
static HEAP_MEM_HEADER* GetNeighbouringFreeSlot(HEAP_MEM_HEADER* mem_header,
                                                   HEAP_PARTITION_TAG *tag)
{

    HEAP_MEM_HEADER* prev_free_slot = tag->malloc_free_list;

    /*
        Locate position between 2 free blocks.  Return pointer to previous block.
    */
    while ( !((mem_header > prev_free_slot) && (mem_header < prev_free_slot->next_m_head)) )
    {

        /*
            It is possible we have reached the end of the free block list
        */
        if ((prev_free_slot >= prev_free_slot->next_m_head) &&
            ((mem_header > prev_free_slot) || (mem_header < prev_free_slot->next_m_head)))
        {
            break;
        }

        /*
            If the requested mem_header is already in the malloc_free_list.
        */

        if (mem_header == prev_free_slot)
        {
            break;
        }

        prev_free_slot = prev_free_slot->next_m_head;
    }

    return prev_free_slot;
}


/*******************************************************************************
 *
 *  Function Name : HeapFree (Formally APIFree)
 *
 *  Description   : Release a previously allocated block of heap memory.
 *
 *  Parameters    : memblock - Pointer to allocated memory block
 *
 *  Changes       : Free memory list.
 *
 *  Returns       : Nothing
 *
 ******************************************************************************/
static void HeapFree(void *memblock, HEAP_PARTITION_TAG *tag)
{
    HEAP_MEM_HEADER *mem_header;
    HEAP_MEM_HEADER *prev_free_slot;
    HEAP_MEM_HEADER *memblock_end;
#ifdef HEAP_DEBUG
    size_t size;
#endif

    if (memblock != NULL)
    {
        /* Get pointer to memory header, generally starts 8 bytes before memory block */
        mem_header = HEAP_MEM_SUBPTR(memblock, (sizeof(HEAP_MEM_HEADER) / sizeof(void *)));

#ifdef HEAP_DEBUG     /* Work out size for debugging here as HEAP_mem_header will change */
        size = ((mem_header->size * sizeof(void *)) - sizeof(HEAP_MEM_HEADER));
#endif

        if (ValidateHeaderSpace(mem_header,tag) == TRUE)
        {
            prev_free_slot = GetNeighbouringFreeSlot(mem_header,tag);

            /* Validate data space and get pointer to data end */
            memblock_end = ValidateDataSpace(mem_header, prev_free_slot,tag);

            if (memblock_end != NULL)
            {

                /* Now merge block we are free'ing into a neighbouring free block, if possible */
                if (HEAP_MEM_ADDPTR(prev_free_slot, prev_free_slot->size) == mem_header)
                {
                    /*
                        Neighbouring free slot was on the 'left' of slot to free.  Join them to make
                        one free area if possible
                    */

                    prev_free_slot->size += mem_header->size;
                    mem_header = prev_free_slot;
                }
                else if((HEAP_MEM_ADDPTR(prev_free_slot, prev_free_slot->size) > mem_header) && (prev_free_slot <= mem_header))
                {
                    return;
                }
                else
                {
                    /* Link into free block list as a free block */
                    mem_header->next_m_head = prev_free_slot->next_m_head;
                    prev_free_slot->next_m_head = mem_header;
                }

                /* It may be possible to merge this slot into a rightmost free slot */
                if (memblock_end == mem_header->next_m_head)
                {
                    mem_header->size += mem_header->next_m_head->size;
                    mem_header->next_m_head = mem_header->next_m_head->next_m_head;
                }

                tag->malloc_free_list = mem_header;

#ifdef HEAP_DEBUG
                memset(memblock, HEAP_MEMORY_DELETED, size);
#endif
            }
        }
    }
}



/*******************************************************************************
 *
 *  Function Name : HeapMemsize
 *
 *  Description   : Calculate and return the size of an allocated memory block.
 *
 *  Parameters    : memblock - Pointer to allocated memory block
 *
 *  Changes       : Nothing
 *
 *  Returns       : Size in bytes of allocated memory object.
 *
 ******************************************************************************/
static size_t HeapMemsize(void *memblock)
{
    size_t size;
    HEAP_MEM_HEADER *mhead;

    /* Get memory header, and return size minus the size of the memory header */
    mhead = HEAP_MEM_SUBPTR(memblock, (sizeof(HEAP_MEM_HEADER) / sizeof(void *)));
    size = ((mhead->size * sizeof(void *)) - sizeof(HEAP_MEM_HEADER));

    return size;
}



/*******************************************************************************
 *
 *  Function Name : BucketMalloc
 *
 *  Description   : Allocate space for a bucket sized allocation.  If the bucket
 *                  does not have any subheaps which have free space, a new subheap
 *                  will be created and added to the bucket list.
 *
 *  Parameters    : bucket - Bucket ID
 *
 *  Changes       : Will create a new sub heap, or modify the block_mask of an
 *                  existing subheap.
 *
 *  Returns       : Pointer to offset within HEAP_SUB_BLOCK.  The memory available to
 *                  caller will be 4 * bucket bytes.
 *
 ******************************************************************************/
static void* BucketMalloc(uint32_t bucket,HEAP_PARTITION_TAG *tag)
{
    void* result = NULL;
    uint32_t usebit = 1;
    uint32_t* mem_location;
    uint32_t slot = bucket - HEAP_FIRST_BUCKET;
    HEAP_SUB_BLOCK* subblock = tag->bucket_list[slot];

    /* Search for a sub heap which is unused within 'bucket' specified */
    while ((subblock != NULL) && (subblock->block_mask == HEAP_BUCKET_FULL))
    {
        subblock = subblock->next;
    }

    if (subblock == NULL)
    {
        /*
            No space in any defined subblocks for this bucket, try and create a new subblock,
            which should be 32 x the size of the initial allocation.

            Allocation should look like
            sizeof(HEAP_SUB_BLOCK) + (32 * (bytes requested))
        */
        subblock = (HEAP_SUB_BLOCK*) HeapMalloc((size_t) (sizeof(HEAP_SUB_BLOCK) + (32 * bucket * sizeof(uint32_t))), tag);
        if (subblock != NULL)
        {
            /*
                Malloc was OK, maintain integrity of allocation list.  New allocations
                become the HEAD of the list
            */
            subblock->previous = NULL;
            subblock->next = tag->bucket_list[slot];
            if (subblock->next)
            {
                subblock->next->previous = subblock;
            }
            tag->bucket_list[slot] = subblock;

            subblock->block_mask = HEAP_BUCKET_EMPTY;
        }
    }

    if (subblock != NULL)
    {
        /*
            We have a bucket for the size of this data, see if there is any free
            spaces in the bucket by checking the block mask
        */
        mem_location = (uint32_t*)(subblock + 1);

        /*
            Each subblock can have up to 32 allocations of a given size - find
            next free space
        */
        while ((subblock->block_mask & usebit) != 0)
        {
            usebit <<= 1;
            mem_location += bucket;     /* move to next location in bucket */
        }

        subblock->block_mask |= usebit;
        result = (void*)mem_location;
    }

    return result;
}

/*******************************************************************************
 *
 *  Function Name : FindBucketForPointer
 *
 *  Description   : Find the bucket for a given pointer previously allocated by
 *                : APIMalloc().  This function is also used to delete allocations,
 *                  although it is not good to have a function which does 2 things,
 *                  this was left as is for speed, which is important or this small
 *                  allocations/deletions.
 *
 *  Parameters    : ptr - Pointer to memory block allocated by APIMalloc()
 *                : kill_on_find - Delete block/bucket once found
 *
 *  Changes       : if kill_on_find is not 0 and the bucket containing memory
 *                : pointed to by 'ptr' is found, ther memory is free'd from
 *                : the bucket.
 *
 *  Returns       : Bucket number containing memory block
 *
 ******************************************************************************/
/*******************************************************************************
 * Step 1: Find whether the pointer is of bucket range or not
 *
 * Step 2: Find whether the pointer is generated for heap(multiple slots allocated)
 *          or for bucket request
 *
 *          If the pointer is not divisible by the bucket range, then it is heap
 *          generated one.
 *          The same logic is not valid for bucket value 1, as we give ptr+4 which
 *          is again divisible by 4.
 *
 * Step 3: if pointer is heap generated then reset the number of bits to be else
 *              not.
 *******************************************************************************/
static uint32_t FindBucketForPointer(void *ptr, HEAP_PARTITION_TAG *tag, BOOLEAN kill_on_find)
{
    uint32_t result = (uint32_t)-1;
    uint32_t bucket;
    HEAP_SUB_BLOCK* subheap;
    uint32_t* start;                   /* Start of data within sub heap */
    uint32_t* end;                     /* End of data within sub heap */
    uint32_t offset;
    uint32_t total_index;

    DIAG_DECLARE_FUNCTION("FindBucketForPointer");

    /* For each bucket */
    for (bucket = HEAP_FIRST_BUCKET; bucket <= HEAP_LAST_BUCKET; bucket++)
    {
        subheap = tag->bucket_list[bucket - HEAP_FIRST_BUCKET];
        DIAG_LOG_INFO(f_memman_logging_id,("GSR: bucket 0x%X subheap 0x%X", bucket, subheap));
        while (subheap != NULL)
        {
            DIAG_LOG_INFO(f_memman_logging_id,("GSR: subheap->block_mask 0x%X", subheap->block_mask));
            if (subheap->block_mask != HEAP_BUCKET_EMPTY)
            {
                start = (uint32_t*)(subheap + 1);
                end = start + (bucket * 32);

                DIAG_LOG_INFO(f_memman_logging_id,("GSR: ptr 0x%X start 0x%X end 0x%X", ptr, start, end));
                /* Step 1 */
                if (((uint32_t*)ptr >= start) && ((uint32_t*)ptr < end))
                {
                    DIAG_LOG_INFO(f_memman_logging_id,("GSR: Inside kill_on_find %u", kill_on_find));
                    /* pointer is in this sub block somewhere */
                    /* Delete this allocation once bucket found */
                    if (kill_on_find)
                    {
                        if( (((uint32_t*)ptr - start) % bucket != 0U) )
                        {
                            DIAG_LOG_WARN(f_memman_logging_id,("Inside *ptr-1 0x%X [0] %u [1] 0x%X",
                                        *((uint32_t*)ptr - 1),
                                        ((uint8_t*)((uint32_t*)ptr - 1))[0],
                                        ((uint16_t*)((uint32_t*)ptr - 1))[1]));
                            total_index = ((uint8_t*)((uint32_t*)ptr - 1))[0];
                            ptr = (UBYTE*)ptr - 4U;
                            DIAG_LOG_INFO(f_memman_logging_id,("ptr 0x%X start 0x%X sub 0x%X bucket %u total_index %u",
                                        ptr,
                                        start,
                                        ((uint32_t*)ptr - start),
                                        bucket,
                                        total_index));

                            offset = (uint32_t)(((uint32_t*)ptr) - start);

                           /* offset is how many unsigned ints into the data the pointer is */

                            offset /= bucket;       /* divide by unsigned int s per entry, offset is
                                               now 0..31 for bucket slot offset */
                            DIAG_LOG_INFO(f_memman_logging_id,("now ptr is 0x%X offset %u", ptr, offset));
                            while(total_index != 0U)
                            {
                                /* Step 3 */
                                subheap->block_mask &= (~((uint32_t)1 << offset));
                                DIAG_LOG_INFO(f_memman_logging_id,("Reset'ed Bit %u total_index %u mask 0x%X", offset, total_index, subheap->block_mask));
                                offset++;
                                total_index--;
                            }
                        }
                        else
                        {
                            /* Step 3 */
                            offset = (uint32_t)(((uint32_t*)ptr) - start);

                            /* offset is how many unsigned ints into the data the pointer is */

                            offset /= bucket;       /* divide by unsigned int s per entry, offset is
                                           now 0..31 for bucket slot offset */
                            subheap->block_mask &= (~((uint32_t)1 << offset));
                        }

                        if (subheap->block_mask == HEAP_BUCKET_EMPTY)
                        {
                            /* This free managed to empty the bucket list, remove subheap from list */
                            if (subheap->previous != NULL)
                            {
                                subheap->previous->next = subheap->next;
                            }
                            if (subheap->next != NULL)
                            {
                                subheap->next->previous = subheap->previous;
                            }

                            if (tag->bucket_list[bucket - HEAP_FIRST_BUCKET] == subheap)
                            {
                                tag->bucket_list[bucket - HEAP_FIRST_BUCKET] = subheap->next;
                            }
                            HeapFree((void*)subheap,tag);
                        }
                    }

                    result = bucket;
                    break;
                }

            }
            subheap = subheap->next;
        }
        if (result != (uint32_t)-1)
        {
            break;
        }
    }

    return result;
}

/*******************************************************************************
 *
 *  Function Name : GetMemoryFromBuckets
 *
 *  Description   : Allocate a contiguous memroy from bucket slots
 *
 *  Parameters    : size - the requested size by clients.
 *                  start_bucket - the first bucket to start for verification
 *                  end_bucket - the last bucket to be verified
 *                  direction - either +ve/-ve direction
 *                  tag - memory area tag
 *
 *  Changes       : Will return pointer
 *
 *  Returns       : Pointer or NULL
 *
 ******************************************************************************/
static void*  GetMemoryFromBuckets(uint32_t size,
                                   uint32_t start_bucket,
                                   uint32_t end_bucket,
                                   uint32_t direction,
                                   HEAP_PARTITION_TAG *tag)
{
    uint32_t bucket= 0;
    HEAP_SUB_BLOCK* subheap;
    uint32_t* mem_location;
    uint32_t usebit = 1;
    uint32_t usebitidx = 0;
    uint32_t *ptr = NULL;
    uint32_t count = 0;
    uint32_t start_idx = 0;
    uint32_t total_idx = 0;
    uint32_t end_idx = 0;
#if defined(HEAP_DEBUG) || defined(ENABLE_MEMORY_POOL_HANDLE_INFO) || defined(ENABLE_MEMORY_CHECKER)
    uint32_t current_free_mem;
    uint32_t largest_block_size;
#endif

    DIAG_DECLARE_FUNCTION("GetMemoryFromBuckets");

#if defined(HEAP_DEBUG) || defined(ENABLE_MEMORY_POOL_HANDLE_INFO) || defined(ENABLE_MEMORY_CHECKER)
    HeapGetMemStats(&current_free_mem, &largest_block_size, tag);

    DIAG_LOG_WARN(f_memman_logging_id,("Before current_free_mem %u largest_block_size %u",
                current_free_mem,
                largest_block_size));
#endif

    for (;;)
    {
        if(HEAP_TRAVERSE_POSITIVE_DIRECTION == direction)
        {
            /* Traverse either the start bucket reaches end bucket or the pointer is NULL */
            if(!((start_bucket <= end_bucket) && (NULL == ptr)))
            {
                break;
            }
            bucket = start_bucket;
            start_bucket += 1U;
        }
        else
        {
            /* Traverse either the end bucket reaches start bucket or the pointer is NULL */
            if(!((start_bucket >= end_bucket) && (NULL == ptr)))
            {
                break;
            }
            bucket = start_bucket;
            start_bucket -= 1U;
        }

        DIAG_LOG_WARN(f_memman_logging_id,("Entering for Bucket %u ptr 0x%X", bucket, ptr));
        subheap = tag->bucket_list[bucket - HEAP_FIRST_BUCKET];
        DIAG_LOG_WARN(f_memman_logging_id,("bucket is %u subheap 0x%X ptr 0x%X", bucket, subheap, ptr));
        while ((subheap != NULL) && (NULL == ptr))
        {
            count = 0;
            usebitidx = 0;
            usebit = 1;
            start_idx = 0;
            end_idx = 0;
            ptr = NULL;
            total_idx = 0;
            DIAG_LOG_WARN(f_memman_logging_id,("GSR: bucket %u block_mask 0x%X",
                            bucket,
                            subheap->block_mask));
            if (subheap->block_mask != HEAP_BUCKET_FULL)
            {
                /*
                    We have a bucket for the size of this data, see if there is any free
                    spaces in the bucket by checking the block mask
                */
                mem_location = (uint32_t*)(subheap + 1U);

                /*
                    Each subblock can have up to 31 allocations of a given size - find
                    next free space
                */
                while (usebitidx < 32)
                {
                    /* Try to get contiguous Memory for this request */
                    if((subheap->block_mask & usebit) == 0U)
                    {
                        count++;
                        if(NULL == ptr)
                        {
                            DIAG_LOG_WARN(f_memman_logging_id,("GSR: usebitidx %u is NULL", usebitidx));
                            ptr = mem_location + (bucket * usebitidx);
                            start_idx = usebitidx;
                        }
                        DIAG_LOG_WARN(f_memman_logging_id,("GSR: count %u (count * bucket * 4) %u size %u", count, (count * bucket * 4), size));
                        if((count * bucket * 4) >= size)
                        {
                            end_idx = usebitidx;
                            DIAG_LOG_WARN(f_memman_logging_id,("GSR: Got Enough Size start_idx %u end_idx %u", start_idx, end_idx));
                            break;
                        }
                    }
                    else
                    {
                        count = 0U;
                        ptr = NULL;
                    }
                    usebitidx++;
                    usebit <<= 1;
                }

                if(end_idx != 0)
                {
                    if(NULL != ptr)
                    {
                        /* Set Block mask for the number of slots allocated */
                        total_idx = end_idx - start_idx + 1;
                        while(end_idx >= start_idx)
                        {
                            DIAG_LOG_WARN(f_memman_logging_id,("GSR: Setting Idx %u", start_idx));
                            subheap->block_mask |= (1 << start_idx);
                            start_idx++;
                        }
                    }
                }
                else
                {
                    ptr = NULL;
                }
            }
            subheap = subheap->next;
        }
    }

#if defined(HEAP_DEBUG) || defined(ENABLE_MEMORY_POOL_HANDLE_INFO) || defined(ENABLE_MEMORY_CHECKER)
    HeapGetMemStats(&current_free_mem, &largest_block_size, tag);

    DIAG_LOG_WARN(f_memman_logging_id,("After current_free_mem %u largest_block_size %u\n",
                current_free_mem,
                largest_block_size));
#endif

    DIAG_LOG_WARN(f_memman_logging_id,("total_idx %u will return ptr 0x%X BUT\n", total_idx, ptr));
    if((NULL != ptr) && (total_idx > 1U))
    {
        /*
         * If pointer is available and is having multiple slots,
         * then add 0xAD in higher byhtes and add total index in lower two bytes.
         */
        memset((UBYTE*)ptr, total_idx, 1U);
        memset((UBYTE*)ptr + 2, 0xADU, 2U);
        DIAG_LOG_WARN(f_memman_logging_id,("*ptr 0x%X\n", *ptr));
        ptr = (uint32_t *)((UBYTE*)ptr + 4U);
    }

    return ptr;
}

/*******************************************************************************
 *
 *  Function Name : FindBucketForHeapPointer
 *
 *  Description   : Allocate a contiguous memroy from bucket slots
 *
 *  Parameters    : size - the requested size by clients.
 *                  bucket_in - the requested bucket
 *                  tag - memory area tag
 *
 *  Changes       : Will return pointer
 *
 *  Returns       : Pointer or NULL
 *
 ******************************************************************************/
static void * FindBucketForHeapPointer(uint32_t size,
                                       uint32_t bucket_in,
                                       HEAP_PARTITION_TAG *tag)
{
    uint32_t bucket_min_val = 0U;
    uint32_t bucket_min_val_mod = 0U;
    uint32_t start_bucket;                   /* Start of data within sub heap */
    uint32_t end_bucket;                     /* End of data within sub heap */
    uint32_t *ptr = NULL;

    DIAG_DECLARE_FUNCTION("FindBucketForHeapPointer");

    size += 4U; /* Header 4 Bytes */

    /* Find the minimum bucket that can be travered for memory */
    bucket_min_val = (size / (4U * 31U));

    /* Find if the size requested is exact fit of a bucket or the next bucket to be selected */
    bucket_min_val_mod = (size % (4U * 31U));
    if(bucket_min_val_mod != 0U)
    {
        bucket_min_val += 1U;
    }

    DIAG_LOG_WARN(f_memman_logging_id,("bucket_in %u bucket_min_val %u  HEAP_FIRST_BUCKET %u bucket_min_val_mod %u size %u",
                    bucket_in, bucket_min_val, HEAP_FIRST_BUCKET, bucket_min_val_mod, size));
    if(bucket_min_val == HEAP_FIRST_BUCKET)
    {
        /*
         * The Least bucket that can be travered is '2'
         * The reason is handling bucket size '4' is typical & may result
         * into performance issues
         */
        bucket_min_val = HEAP_SECOND_BUCKET;
    }

    if(bucket_in < HEAP_LAST_BUCKET)
    {
        /*
         * Start traversing from next bucket as the requested bucket is
         * already verified and is failed by bucket manager.
         * Traverse until the last bucket in positive direction to get it.
         */
        start_bucket = bucket_in + 1U;
        end_bucket = HEAP_LAST_BUCKET;
        ptr = GetMemoryFromBuckets(size, start_bucket, end_bucket, HEAP_TRAVERSE_POSITIVE_DIRECTION, tag);
        DIAG_LOG_WARN(f_memman_logging_id,("Positive Direction returned: 0x%X", ptr));
        if(NULL == ptr)
        {
            DIAG_LOG_WARN(f_memman_logging_id,("Positive did not give memory: Start -ve"));
            /*
             * Memory could not be found in positive direction.
             * So, start traversal in reverse direction till the minimum bucket
             * which can give memory to this requested size, which is in less bucket
             * sizes than the requested bucket. This results in giving multiple
             * slots than giving single in positive direction.
             */
            start_bucket = bucket_in - 1U;
            end_bucket = bucket_min_val;
            ptr = GetMemoryFromBuckets(size, start_bucket, end_bucket, HEAP_TRAVERSE_NEGATIVE_DIRECTION, tag);
        }
    }
    else
    {
        /*
         * Start traversing from Last bucket to the minimum bucket
         * that can give memory to this request. The traversal is in
         * reverse direction.
         */
        start_bucket = HEAP_LAST_BUCKET;
        end_bucket = bucket_min_val;
        ptr = GetMemoryFromBuckets(size, start_bucket, end_bucket, HEAP_TRAVERSE_NEGATIVE_DIRECTION, tag);
        DIAG_LOG_WARN(f_memman_logging_id,("Positive Direction returned: 0x%X", ptr));
    }

    DIAG_LOG_WARN(f_memman_logging_id,("Returning ptr 0x%X\n", ptr));

    return ptr;
}

/*******************************************************************************
 *
 *  Function Name : HeapMemSize
 *
 *  Description   : Function to determine the size of a chunk of memory previously
 *                : allocated with HEAP_Alloc().
 *
 *  Parameters    : ptr - Pointer to start of memory block allocated by HEAP_Alloc()
 *
 *  Changes       : Nothing
 *
 *  Returns       : Size in bytes of memory pointer to by 'ptr'
 *
 ******************************************************************************/
static size_t HeapMemSize(void* ptr,HEAP_PARTITION_TAG *tag)
{
    size_t result = 0;
    uint32_t bucket;

    if (ptr != NULL)
    {
        bucket = FindBucketForPointer(ptr, tag, FALSE);

        if (bucket == (uint32_t)-1)
        {
            /* memory wasnt allocated using bucket allocation, return normal memsize */
            result = HeapMemsize(ptr);
        }
        else
        {
            /* return the bucket 'block' size */
            result = (size_t) bucket * sizeof(uint32_t);
        }
    }

    return result;
}

#if defined(HEAP_DEBUG) || defined(ENABLE_MEMORY_POOL_HANDLE_INFO) || defined(ENABLE_MEMORY_CHECKER)
/***************************************************************************************************************
 *
 *  Function Name : HeapGetMemStats
 *
 *  Description   : This function allows the application to get the status of the heap memory
 *                              at any particular time. The total free memory currently available and the
 *                              size of the largest block of memory are given in these stats
 *
 *  Parameters    : current_free_mem - pointer to store the currently available free memory
 *                : largest_block_size - pointer to store the largest contiguous memory size
 *  Changes       : size
 *  Returns       : OK
 *                :ILLEGAL_PARAMETER
 *
 ***************************************************************************************************************/
static void HeapGetMemStats(uint32_t *current_free_mem,
                            uint32_t *largest_block_size,
                            HEAP_PARTITION_TAG *tag)
{
    HEAP_MEM_HEADER* current_slot;
    USHORT i,j;
    HEAP_SUB_BLOCK* sub_block;
    uint32_t use_bit;

    if((NULL != current_free_mem) && (NULL != largest_block_size))
     {
        *current_free_mem = 0;
        *largest_block_size = 0;
        current_slot = tag->malloc_free_list;
        do
        {
            *current_free_mem += current_slot->size;
            if(*largest_block_size < current_slot->size)
            {
                *largest_block_size  =  current_slot->size;
            }
            current_slot = current_slot->next_m_head; /* Move to next */
        } while (current_slot != tag->malloc_free_list);

        /*Now we need to see how much free memory is there in the buckets*/
        for(i = HEAP_FIRST_BUCKET; i<=HEAP_LAST_BUCKET; i++)
        {
            for(sub_block = tag->bucket_list[i - HEAP_FIRST_BUCKET]; sub_block != NULL; sub_block = sub_block->next)
            {
                if(sub_block->block_mask != HEAP_BUCKET_FULL)
                {
                    use_bit = 1;

                    /*There can be 32 allocations in a bucket. We need to check all slots.*/
                    for(j = 0;j<32;j++)
                    {
                        if((sub_block->block_mask & use_bit) == 0)
                        {
                            *current_free_mem += i; /*Allocation size is equal to the bucket slot no.*/
                            /*we need not care about largest_block_size because bucket allocation is used
                            only for tiny size requests. Largest allocation size would be 14 bytes*/
                        }
                        use_bit <<= 1;
                    }
                }
            }
        }
        /*The size which we have got is the size in uint32_t
        So to get the  size in bytes, we must multiply by 4*/
        *current_free_mem *= sizeof(void*);
        *largest_block_size *= sizeof(void*);
    }
}
#endif /* defined(HEAP_DEBUG) || defined(ENABLE_MEMORY_POOL_HANDLE_INFO) */



/*******************************************************************************
 *
 *  Function Name : MemGetMemorySize
 *
 *  Description   : Returns the memory size based on the info type
 *
 *  Parameters    : pool - memory pool pointer
 *                  info_type - required info type
 *
 *  Returns       : memory value result based on info type
 *
 ******************************************************************************/
uint32_t MemGetMemorySize(MEMMAN_API_MemoryPoolHandle* pool,
                          MEMMAN_API_MemInfo info_type)
{
    uint32_t result = 0U;
    uint32_t current_free_mem = 0U;
#ifdef ENABLE_MEMORY_POOL_HANDLE_INFO
    uint32_t largest_block_size = 0U;
#endif
    HEAP_PARTITION_NODE *node;
    HEAP_PARTITION_TAG *tag = NULL;

    DIAG_DECLARE_FUNCTION("MemGetMemorySize");

    node = (HEAP_PARTITION_NODE *)(pool->mem_pool_handle);
    tag = &(node->tag);

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&tag->mutex))
    {
        DIAG_LOG_WARN(f_memman_logging_id,("SYSTEMUTIL_THR_MutexLock failed !!!\n"));
    }
    else
    {
#ifdef ENABLE_MEMORY_POOL_HANDLE_INFO
        HeapGetMemStats(&current_free_mem,
                        &largest_block_size,
                        tag);
#endif /* ENABLE_MEMORY_POOL_HANDLE_INFO */
        switch (info_type)
        {
            case MEMMAN_API_MemInfoPoolTotalSize:
            case MEMMAN_API_MemInfoHighWaterMark:
            {
                result = tag->maxSize;
            }
            break;

            case MEMMAN_API_MemInfoPoolFreeSize:
            {
                result = current_free_mem;
            }
            break;

            case MEMMAN_API_MemInfoBlockHeaderSize:
            {
                result = HEAP_GetHeaderSize();
            }
            break;

            case MEMMAN_API_MemInfoMaxAllocatedSize:
            {
                result = tag->maxSize - current_free_mem;
            }
            break;

            default:
            {
                DIAG_LOG_ERROR(f_memman_logging_id, ("Case not handled info_type %u", info_type));
            }
            break;
        }

        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock(&tag->mutex))
        {
            DIAG_LOG_WARN(f_memman_logging_id,("SYSTEMUTIL_THR_MutexUnlock failed !!!"));
        }
    }

    return result;
}

#ifdef ENABLE_MEMORY_CHECKER
uint32_t Heap_GetFreeSize(HEAP_PARTITION_HANDLE partition_handle)
{
    HEAP_PARTITION_NODE *node = (HEAP_PARTITION_NODE *)partition_handle;
    HEAP_PARTITION_TAG *tag = &(node->tag);
    uint32_t current_free_mem = 0, largest_block_size = 0;

    HeapGetMemStats(&current_free_mem, &largest_block_size,tag);
    return current_free_mem;
}
#endif

/***************************************************************************************************************
 *
 *  Function Name : FreePartitonNode
 *
 *  Description   : Frees a node from the list of partition nodes
 *
 *  Parameters    : node - pointer to the node to be freed
 *  Returns       : HEAP_STATUS_OK - Freed successfully.
 *                  HEAP_STATUS_FAILED - Failed to free the partition node
 ***************************************************************************************************************/
static HEAP_STATUS FreePartitonNode(HEAP_PARTITION_NODE *node)
{
    HEAP_STATUS status = HEAP_STATUS_FAILED;

    if(node != NULL)
    {
        memset(&(node->tag), 0 ,sizeof(node->tag));
        node->is_used = FALSE;
        status = HEAP_STATUS_OK;
    }
    return status;
}

/***************************************************************************************************************
 *
 *  Function Name : GetPartitionNode
 *
 *  Description   : Gets a Free node from the list of partition nodes
 *
 *  Parameters    : None
 *  Returns       : HEAP_PARTITION_NODE * - pointer to free node if free node found.
 *                  NULL - If no free node is found
 ***************************************************************************************************************/
static HEAP_PARTITION_NODE *GetPartitionNode(void)
{
    uint8_t indx = 0;
    HEAP_PARTITION_NODE *node = NULL;

    for(; indx<HEAP_MAX_PARTITIONS; indx++)
    {
        if(f_partition_list[indx].is_used == FALSE)
        {
            f_partition_list[indx].is_used = TRUE;
            node = &(f_partition_list[indx]);
            break;
        }
    }

    return node;
}


/***************************************************************************************************************
 *
 *  Function Name : InitialisePartitionTag
 *
 *  Description   : Initialises the partition tag.
 *                  - Initialises the heap free list and bucket list
 *
 *  Parameters    : [IN]tag - POinter to the partition tag to be initialised
 *                  [IN]baseAddr - Pointer to the base address
 *                  [maxSize] - size of the block being allocated
 *  Returns       : HEAP_STATUS_OK - Success
 *                  HEAP_STATUS_FAILED - Failed
 *                  HEAP_STATUS_NO_MORE_MEMORY - Failed to allocate memory
 ***************************************************************************************************************/

static HEAP_STATUS InitialisePartitionTag(HEAP_PARTITION_TAG *tag,
                                            void *baseAddr,
                                            uint32_t maxSize)
{
    HEAP_STATUS status = HEAP_STATUS_FAILED;

    DIAG_DECLARE_FUNCTION("InitialisePartitionTag");

    do
    {
        tag->malloc_buffer_base = baseAddr;
        tag->malloc_buffer_top = ((UBYTE *)tag->malloc_buffer_base + maxSize);
        tag->maxSize = maxSize;
        tag->ucount = 1U;  /* shared pools are not supported */

        if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexInit(
                               &tag->mutex, NULL, NULL)))
        {
            status = HEAP_STATUS_FAILED;
            DIAG_LOG_INFO(f_memman_logging_id,
                         ("Mutex creation failed "));
            break;
        }

        /* Initialise the heap here */
        HeapIntialise(tag);

        status = HEAP_STATUS_OK;
    }while(FALSE);

    return status;
}
/***************************************************************************************************************
 *
 *  Function Name : Memmgr_Alloc
 *
 *  Description   : This function allocates a block for the requested size from the pool
 *                  that was requested
 *
 *  Parameters    : pool - pool from which the memory should be allocated
 *                : size - requested size in bytes
 *  Returns       : void * - pointer to block if successfull
 *                : NULL - On failure to allocate
 *
 ***************************************************************************************************************/
static void *Memmgr_Alloc(HEAP_PARTITION_TAG *tag, uint32_t size)
{
    void* result = NULL;
    uint32_t bucket;

    DIAG_DECLARE_FUNCTION("Memmgr_Alloc");

    if (size > 0)
    {
        size = HEAP_MEM_ALIGNED(size);

        /*
            If this is a small allocation, then use bucket allocation.
            Different size allocations go into different buckets.

            Sizes 4 to 56 (size / 4 = bucket to use) bytes will use bucket
            allocation.  size is always a multiple of 4 (4 byte bounderies)
        */
        bucket = (uint32_t)(size / sizeof(uint32_t));
        if ((bucket >= HEAP_FIRST_BUCKET) && (bucket <= HEAP_LAST_BUCKET))
        {
            result = BucketMalloc(bucket,tag);

        }

        /*
            If the size is not suitable for a bucket or there is no
            bucket space (>56 bytes)
        */
        if (result == NULL)
        {
            /* Use the default heap allocation */
            result = HeapMalloc(size,tag);
        }

        if(NULL == result)
        {
            if(size <= 1736) /* 1736 is 31*56 which is max size can be given for any bucket alloc at this point */
            {
                /* The logs are intentionally added to get as warning to say that we entered into buckets for heap */
                DIAG_LOG_WARN(f_memman_logging_id,("This is Prblem: Base 0x%x Top 0x%X size %u", tag->malloc_buffer_base, tag->malloc_buffer_top, size));
                result = FindBucketForHeapPointer(size, bucket, tag);
                DIAG_LOG_WARN(f_memman_logging_id,("This is Prblem: but ptr is 0x%X", result));
            }
            else
            {
                DIAG_LOG_WARN(f_memman_logging_id,("Ptr is not possible size is %u", size));
            }
        }
    }

    return result;
}


/***************************************************************************************************************
 *
 *  Function Name : MemMgr_Free
 *
 *  Description   : This function frees the block of memory that was allocated previously
 *
 *  Parameters    : tag - tag pointing to partition from which the memory should be allocated
 *                : ptr - pointer to the block to be released
 *  Returns       : None
 *
 ***************************************************************************************************************/
static void MemMgr_Free(HEAP_PARTITION_TAG *tag, void* ptr)
{
    if (FindBucketForPointer(ptr, tag, TRUE) == (uint32_t)-1)
    {
        /* Default free */
        HeapFree(ptr,tag);
    }
}

/*******************************************************************************
 *
 *  Function Name : HEAP_Create_Partition
 *
 *  Description   : Creates a partition for the requested size.
 *
 *  Parameters    : [IN]baseAddr - Base address of the block used to create a partition
 *                  [IN]size - Size of the memory block passed
 *                  [OUT]partition_handle - Handle returned which identifies the partition
 *
 *  Returns       : HEAP_STATUS_OK - Success
 *                  HEAP_STATUS_FAILED - Failed
 *                  HEAP_STATUS_NO_MORE_MEMORY - Failed to allocate memory
 *
 ******************************************************************************/

HEAP_STATUS HEAP_Create_Partition(void *baseAddr,
                                  uint32_t size,
                                  HEAP_PARTITION_HANDLE *partition_handle)
{
    HEAP_STATUS status = HEAP_STATUS_FAILED;
    HEAP_PARTITION_NODE *partition = NULL;

    DIAG_DECLARE_FUNCTION("HEAP_Create_Partition");

    if ((NULL != baseAddr) && (NULL != partition_handle) && (size > 0))
    {
        do
        {
            /* Partition list is not sem protected as only CMC-F memman is going
               to use it now */
            /* Allocate a new partition node */
            partition = GetPartitionNode();
            if (NULL == partition)
            {
                DIAG_LOG_ERROR(f_memman_logging_id,("MAX Partitions reached \n"));
                status = HEAP_STATUS_NO_MORE_MEMORY;
                break;
            }

            /* Initialise the partition  by using the given buffer
               to initialise the free list and bucket list */
            status = InitialisePartitionTag(&(partition->tag), baseAddr, size);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_ERROR(f_memman_logging_id,(" InitialisePartitionTag failed \n"));
                break;
            }

            /* The reference to partition node structure shall be used as the handle */
            *partition_handle = (HEAP_PARTITION_HANDLE *)(partition);

            DIAG_LOG_INFO(f_memman_logging_id,
                          ("base addr:%p size:%d handle = 0x%x",
                          baseAddr,
                          partition->tag.maxSize,
                          *partition_handle));

            status = HEAP_STATUS_OK;

        }while(0);
    }
    else
    {
        status = HEAP_STATUS_INVALID_PARAM;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HEAP_Destroy_Partition
 *
 *  Description   : Destroys a partition which was created previously with HEAP_Create_Partition
 *
 *  Parameters    : [IN]partition_handle - Handle returned which identifies the partition
 *
 *  Returns       : HEAP_STATUS_OK - Success
 *                  HEAP_STATUS_FAILED - Failed
 *
 ******************************************************************************/
HEAP_STATUS HEAP_Destroy_Partition(HEAP_PARTITION_HANDLE partition_handle)
{
    HEAP_PARTITION_NODE *node = (HEAP_PARTITION_NODE *)partition_handle;
    HEAP_PARTITION_TAG *tag = NULL;
    HEAP_STATUS status = HEAP_STATUS_FAILED;

    DIAG_DECLARE_FUNCTION("HEAP_Destroy_Partition");

    if(node != NULL)
    {
        tag = &(node->tag);

        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&tag->mutex))
        {
            DIAG_LOG_WARN(f_memman_logging_id,("SYSTEMUTIL_THR_MutexLock failed !!!\n"));
        }
        else
        {
            (void)SYSTEMUTIL_THR_MutexUnlock(&tag->mutex);

            (void)SYSTEMUTIL_THR_MutexDestroy(&tag->mutex);

            status = FreePartitonNode(node);
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HEAP_Alloc
 *
 *  Description   : Allocates a chunk of requested size from the partition passed
 *
 *  Parameters    : [IN]partition_handle - Handle returned which identifies the partition
 *                  [IN] size - Size of memory requested
 *
 *  Returns       : void * - ptr to the block if successful
 *                  NULL - If failed to allocate memory
 *
 ******************************************************************************/

void *HEAP_Alloc(HEAP_PARTITION_HANDLE partition_handle, uint32_t size)
{
    void *result = NULL;
    HEAP_PARTITION_NODE *node = (HEAP_PARTITION_NODE *)partition_handle;
    HEAP_PARTITION_TAG *tag = NULL;
#ifdef HEAP_DEBUG
    uint32_t current_free_mem = 0;
    uint32_t largest_block_size = 0;
#endif

    DIAG_DECLARE_FUNCTION("HEAP_Alloc");

    if (node != NULL)
    {
        tag = &(node->tag);
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&tag->mutex))
        {
            DIAG_LOG_WARN(f_memman_logging_id,("SYSTEMUTIL_THR_MutexLock failed !!!"));
        }
        else
        {
            result = Memmgr_Alloc(tag,size);

#ifdef HEAP_DEBUG
            if(result == NULL)
            {
                HeapGetMemStats(&current_free_mem, &largest_block_size,tag);
                DIAG_LOG_ERROR( f_memman_logging_id,
                                ("Memmgr_Alloc Failed asked size = %ld \n current_free_mem = %lu  \n largest_block_size = %lu",
                                 size,current_free_mem,largest_block_size));
            }
#endif /* HEAP_DEBUG */
            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock(&tag->mutex))
            {
                DIAG_LOG_WARN(f_memman_logging_id,("SYSTEMUTIL_THR_MutexUnlock failed !!!"));
            }
        }
    }
    else
    {
        DIAG_LOG_WARN(f_memman_logging_id,("Invalid partition handle passed !!!"));
    }

    return result;
}

/*******************************************************************************
 *
 *  Function Name : HEAP_Realloc
 *
 *  Description   : Reallocates a chunk of requested size from the partition passed
 *
 *  Parameters    : [IN]partition_handle - Handle returned which identifies the partition
 *                  [IN]old_ptr - Pointer to previoslt allocated block
 *                  [IN] askedSize - New Size of memory requested
 *
 *  Returns       : void * - ptr to the block if successful
 *                  NULL - If failed to allocate memory
 *
 ******************************************************************************/
void* HEAP_Realloc(HEAP_PARTITION_HANDLE partition_handle,
                      void *old_ptr, uint32_t askedSize)
{
    HEAP_PARTITION_NODE *node = (HEAP_PARTITION_NODE *)partition_handle;
    void *result = NULL;
    HEAP_PARTITION_TAG *tag = NULL;

    DIAG_DECLARE_FUNCTION("HEAP_Realloc");

    if (NULL != node)
    {
        tag = &(node->tag);
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&tag->mutex))
        {
            DIAG_LOG_WARN(f_memman_logging_id,("SYSTEMUTIL_THR_MutexLock failed !!!\n"));
        }
        else
        {
            result = Memmgr_Alloc(tag,askedSize);
            if ((result != NULL) && (old_ptr != NULL))
            {
                size_t oldsize = HeapMemSize(old_ptr,tag);

                askedSize = HeapMemSize(result,tag);   /* What you get may not be what you asked for */

                /*
                    If old block is smaller than new, then only copy the old number of
                    bytes to new.  Otherwise, if the new block is smaller, only copy
                    up to 'newsize' bytes.
                */
                memcpy(result, old_ptr, oldsize < askedSize?oldsize:askedSize);

                MemMgr_Free(tag,old_ptr);
            }

            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock(&tag->mutex))
            {
                DIAG_LOG_WARN(f_memman_logging_id,("SYSTEMUTIL_THR_MutexUnlock failed !!!\n"));
            }
        }
    }
    return result;
}

/*******************************************************************************
 *
 *  Function Name : HEAP_Calloc
 *
 *  Description   : Callocs a chunk of requested size from the partition passed
 *
 *  Parameters    : [IN]partition_handle - Handle returned which identifies the partition
 *                  [IN]nbelem - No. of blocks requested
 *                  [IN] size - Size of each block
 *
 *  Returns       : void * - ptr to the block if successful
 *                  NULL - If failed to allocate memory
 *
 ******************************************************************************/
void* HEAP_Calloc(HEAP_PARTITION_HANDLE partition_handle,
                     uint32_t nbelem, uint32_t size)
{
    void * ptr = NULL;
    bool loop_ctrl_flag = false; /* Do Not Alter the value */
    HEAP_PARTITION_NODE *node = (HEAP_PARTITION_NODE *)partition_handle;
    HEAP_PARTITION_TAG *tag = NULL;

    DIAG_DECLARE_FUNCTION("HEAP_Calloc");
    do
    {
        DIAG_LOG_FN_ENTRY(f_memman_logging_id);

        /* Check if parameters are valid */
        if( NULL == node )
        {
            DIAG_LOG_ERROR(f_memman_logging_id, ("Node is null"));
            break;
        }

        tag = &(node->tag);
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&tag->mutex))
        {
            DIAG_LOG_WARN(f_memman_logging_id,("SYSTEMUTIL_THR_MutexLock failed !!!\n"));
            break;
        }

        ptr = Memmgr_Alloc(tag, (nbelem * size));
        if(NULL != ptr)
        {
            memset(ptr, 0, (nbelem * size));
        }

        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock(&tag->mutex))
        {
            DIAG_LOG_WARN(f_memman_logging_id,("SYSTEMUTIL_THR_MutexUnlock failed !!!\n"));
        }

        DIAG_LOG_FN_EXIT(f_memman_logging_id, 0);
    }while(loop_ctrl_flag);

    return (ptr);

}

/*******************************************************************************
 *
 *  Function Name : HEAP_Free
 *
 *  Description   : Frees a chunk from the partition passed
 *
 *  Parameters    : [IN]partition_handle - Handle returned which identifies the partition
 *                  [IN] ptr - pointer to the block to be freed
 *
 *  Returns       : HEAP_STATUS_OK  - Free was successful
 *                  HEAP_STATUS_FAILED - Failed to free the memory
 *                  HEAP_STATUS_INVALID_PARAM - Invalid param passed
 ******************************************************************************/
HEAP_STATUS HEAP_Free(HEAP_PARTITION_HANDLE partition_handle,
                      void* ptr)
{
    HEAP_PARTITION_NODE *node = (HEAP_PARTITION_NODE *)partition_handle;
    HEAP_PARTITION_TAG *tag = NULL;
    HEAP_STATUS status = HEAP_STATUS_FAILED;

    DIAG_DECLARE_FUNCTION("HEAP_Free");

    /* Check if parameters are valid */
    if( NULL != node )
    {
        tag = &(node->tag);
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&tag->mutex))
        {
            DIAG_LOG_WARN(f_memman_logging_id,("SYSTEMUTIL_THR_MutexLock failed !!!\n"));
        }
        else
        {
            MemMgr_Free(tag,ptr);

            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock(&tag->mutex))
            {
                DIAG_LOG_WARN(f_memman_logging_id,("SYSTEMUTIL_THR_MutexUnlock failed !!!\n"));
            }

            status = HEAP_STATUS_OK;
        }
    }
    else
    {
        DIAG_LOG_WARN(f_memman_logging_id,("Invalid partition handle passed !!!\n"));
        status = HEAP_STATUS_INVALID_PARAM;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : HEAP_GetHeaderSize
 *
 *  Description   : Gets the header size of the block
 *
 *  Parameters    : None
 *
 *  Returns       : uint32_t - size of the block header
 ******************************************************************************/
uint32_t HEAP_GetHeaderSize()
{
    return (sizeof(HEAP_MEM_HEADER));
}

#ifdef ENABLE_MEMMAN_POOL_STATS
void Test_MEMMAN_Create(void)
{
    uint8_t slot_index;
    uint8_t bucket_size_index;
    uint8_t bucket_index;
    void *ptr = NULL;
    void *ptr1 = NULL;
    void *ptr2 = NULL;
    void *ptr3 = NULL;
    uint8_t slot_indx_l = 0;
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;

    printf("Test_MEmman_Buckets Entry\n");
    if(MEMMAN_API_STATUS_OK != (status = MEMMAN_API_Init()))
    {
        printf("MEMMAN_API_Init failed not expected \n");
    }

    if(MEMMAN_API_STATUS_OK != (status = MEMMAN_API_MemoryPoolCreateFixedSizeP(&test_pool, "GSR", NULL, 261800)))
    {
        printf("MEMMAN_API_MemoryPoolCreateFixedSizeP failed not expected \n");
    }

    for(bucket_size_index = 1; bucket_size_index <= 14; bucket_size_index++)
    {
        printf("Allocate Size %u\n", (bucket_size_index * 4));
        for(bucket_index = 0; bucket_index < 20; bucket_index++)
        {
            printf("Allocate Bucket %u Time\n", (bucket_index + 1));
            if(bucket_size_index == 14)
            {
                slot_indx_l = 19;
            }
            else
            {
                slot_indx_l = 32;
            }

            for(slot_index = 0; slot_index < slot_indx_l; slot_index++)
            {
                ptr = MEMMAN_API_AllocStaticP(test_pool, (bucket_size_index * 4));
                printf("Allocate Slot %u Time Size %u ptr 0x%X\n", (slot_index+1), (bucket_size_index * 4), ptr);
            }
        }
    }

    for(slot_index = 0; slot_index < 5; slot_index++)
    {
        ptr = MEMMAN_API_AllocStaticP(test_pool, 56);
        printf("Allocate Slot %u Time Size %u ptr 0x%X\n", (slot_index+1), 56, ptr);
    }

    MEMMAN_TEST_PrintStats(test_pool, __FUNCTION__, __LINE__);

    printf("Now, Testing actual changes\n");
    ptr1 = MEMMAN_API_AllocStaticP(test_pool, 14);
    printf("Allocate Slot %u Time Size %u ptr 0x%X\n", (slot_index+1), 14, ptr1);

    MEMMAN_TEST_PrintStats(test_pool, __FUNCTION__, __LINE__);

    ptr2 = MEMMAN_API_AllocStaticP(test_pool, 90);
    printf("Allocate Slot %u Time Size %u ptr 0x%X\n", (slot_index+1), 90, ptr2);

    MEMMAN_API_FreeStaticP(test_pool, ptr1);
    MEMMAN_API_FreeStaticP(test_pool, ptr2);

    MEMMAN_TEST_PrintStats(test_pool, __FUNCTION__, __LINE__);

    ptr2 = MEMMAN_API_AllocStaticP(test_pool, 1000);
    printf("Allocate Slot %u Time Size %u ptr 0x%X\n", (slot_index+1), 1000, ptr2);
    MEMMAN_API_FreeStaticP(test_pool, ptr2);

    MEMMAN_TEST_PrintStats(test_pool, __FUNCTION__, __LINE__);

    ptr1 = MEMMAN_API_AllocStaticP(test_pool, 1500);
    printf("Allocate Slot %u Time Size %u ptr 0x%X\n", (slot_index+1), 1500, ptr1);
//    MEMMAN_API_FreeStaticP(test_pool, ptr2);

    MEMMAN_TEST_PrintStats(test_pool, __FUNCTION__, __LINE__);

    ptr2 = MEMMAN_API_AllocStaticP(test_pool, 200);
    printf("Allocate Slot %u Time Size %u ptr Not Freeing 0x%X\n", (slot_index+1), 200, ptr2);

    MEMMAN_TEST_PrintStats(test_pool, __FUNCTION__, __LINE__);

//    MEMMAN_API_FreeStaticP(test_pool, ptr2);
//    MEMMAN_API_FreeStaticP(test_pool, ptr1);

    ptr3 = MEMMAN_API_AllocStaticP(test_pool, 72);
    printf("Allocate Slot %u Time Size %u ptr Not Freeing 0x%X\n", (slot_index+1), 72, ptr3);

    MEMMAN_TEST_PrintStats(test_pool, __FUNCTION__, __LINE__);

    AssignALLSet(test_pool);

    /* Request for size 40 & make 32 byte as empty */
    ResetBitsofMemoryPoolBucket(test_pool, 8);
    ptr3 = MEMMAN_API_AllocStaticP(test_pool, 40);
    printf("Allocate Slot %u Time Size %u ptr Not Freeing 0x%X\n", (slot_index+1), 40, ptr3);

    MEMMAN_TEST_PrintStats(test_pool, __FUNCTION__, __LINE__);
    SetBitsofMemoryPoolBucket(test_pool, 8);

    AssignALLSet(test_pool);

    /* Request for size 250 & make 32 byte as empty */
    ResetBitsofMemoryPoolBucket(test_pool, 8);
    ptr3 = MEMMAN_API_AllocStaticP(test_pool, 250);
    printf("Allocate Slot %u Time Size %u ptr Not Freeing 0x%X\n", (slot_index+1), 250, ptr3);

    MEMMAN_TEST_PrintStats(test_pool, __FUNCTION__, __LINE__);
    SetBitsofMemoryPoolBucket(test_pool, 8);

    AssignALLSet(test_pool);
    /* Request for size 40 & make 52 byte as empty */
    ResetBitsofMemoryPoolBucket(test_pool, 13);
    ptr3 = MEMMAN_API_AllocStaticP(test_pool, 40);
    printf("Allocate Slot %u Time Size %u ptr Not Freeing 0x%X\n", (slot_index+1), 40, ptr3);

    MEMMAN_TEST_PrintStats(test_pool, __FUNCTION__, __LINE__);
    SetBitsofMemoryPoolBucket(test_pool, 13);

    AssignALLSet(test_pool);
    /* Request for size 130 & make 4 byte as empty (means bits 31 only) */
    ResetBitsofMemoryPoolBucket(test_pool, 1);
    ptr3 = MEMMAN_API_AllocStaticP(test_pool, 130);
    printf("Allocate Slot %u Time Size %u ptr Not Freeing 0x%X\n", (slot_index+1), 130, ptr3);

    MEMMAN_TEST_PrintStats(test_pool, __FUNCTION__, __LINE__);
    MEMMAN_API_FreeStaticP(test_pool, ptr3);
    SetBitsofMemoryPoolBucket(test_pool, 1);

    AssignALLSet(test_pool);
    /* Request for size 110 & make 4 byte as empty (means bits 31 only) */
    ResetBitsofMemoryPoolBucket(test_pool, 1);
    ptr3 = MEMMAN_API_AllocStaticP(test_pool, 110);
    printf("Allocate Slot %u Time Size %u ptr Not Freeing 0x%X\n", (slot_index+1), 110, ptr3);

    MEMMAN_TEST_PrintStats(test_pool, __FUNCTION__, __LINE__);
    MEMMAN_API_FreeStaticP(test_pool, ptr3);
    SetBitsofMemoryPoolBucket(test_pool, 1);

    AssignALLSet(test_pool);
    /* Request for size 40 & make 12 byte as empty (means bits 31 only) */
    ResetBitsofMemoryPoolBucket(test_pool, 3);
    ptr3 = MEMMAN_API_AllocStaticP(test_pool, 40);
    printf("Allocate Slot %u Time Size %u ptr Not Freeing 0x%X\n", (slot_index+1), 40, ptr3);

    MEMMAN_TEST_PrintStats(test_pool, __FUNCTION__, __LINE__);
    MEMMAN_API_FreeStaticP(test_pool, ptr3);
    SetBitsofMemoryPoolBucket(test_pool, 3);

    printf("*********************************New TestCase Added***************************\n");
    AssignALLSet(test_pool);
    /* Request for size 40 & make 12 byte as empty (means bits 31 only) */
    ResetBitsofMemoryPoolBucket(test_pool, 4);
    ptr3 = MEMMAN_API_AllocStaticP(test_pool, 52);
    printf("Allocate Slot %u Time Size %u ptr Not Freeing 0x%X\n", (slot_index+1), 40, ptr3);

    MEMMAN_TEST_PrintStats(test_pool, __FUNCTION__, __LINE__);
    MEMMAN_API_FreeStaticP(test_pool, ptr3);
    SetBitsofMemoryPoolBucket(test_pool, 4);

    AssignALLSet(test_pool);
    /* Request for size 40 & make 12 byte as empty (means bits 31 only) */
    ResetBitsofMemoryPoolBucket(test_pool, 1);
    ptr3 = MEMMAN_API_AllocStaticP(test_pool, 40);
    printf("Allocate Slot %u Time Size %u ptr Not Freeing 0x%X\n", (slot_index+1), 40, ptr3);

    MEMMAN_TEST_PrintStats(test_pool, __FUNCTION__, __LINE__);
    printf("freeing ptr 0x%x\n", ptr3);
    MEMMAN_API_FreeStaticP(test_pool, ptr3);
    SetBitsofMemoryPoolBucket(test_pool, 1);

    printf("Test_MEmman_Buckets Exit\n");
}

#endif /* ENABLE_MEMMAN_POOL_STATS */

