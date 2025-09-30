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

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e553 */


/* Macros to simply do some pointer arithmatic */
#define HEAP_MEM_ADDPTR(p, offset) ((HEAP_MEM_HEADER *)((void **)(p) + (offset)))
#define HEAP_MEM_SUBPTR(p, offset) ((HEAP_MEM_HEADER *)((void **)(p) - (offset)))

#ifndef HEAP_ALIGNMENT
#define HEAP_ALIGNMENT   (4u)
#endif

static HEAP_PARTITION_NODE f_partition_list[HEAP_MAX_PARTITIONS];


/* Rounds 'a' up to the nearest HEAP_ALIGNMENT byte boundery */
/* ULive01302596 - Adding Linux compatible hexconverter for converting *.cfg files to *.h */
#define HEAP_MEM_ALIGNED(a)  ( ((uint32_t)a % HEAP_ALIGNMENT == 0)? (uint32_t)a : (uint32_t)a + (HEAP_ALIGNMENT - ((uint32_t)a % HEAP_ALIGNMENT)) )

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
#ifdef HEAP_DEBUG
static void HeapGetMemStats(uint32_t *current_free_mem, uint32_t *largest_block_size,HEAP_PARTITION_TAG *tag);
#endif /* HEAP_DEBUG */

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
static uint32_t FindBucketForPointer(void *ptr, HEAP_PARTITION_TAG *tag, BOOLEAN kill_on_find)
{
    uint32_t result = (uint32_t)-1;
    uint32_t bucket;
    HEAP_SUB_BLOCK* subheap;
    uint32_t* start;                   /* Start of data within sub heap */
    uint32_t* end;                     /* End of data within sub heap */
    uint32_t offset;

    /* For each bucket */
    for (bucket = HEAP_FIRST_BUCKET; bucket <= HEAP_LAST_BUCKET; bucket++)
    {
        subheap = tag->bucket_list[bucket - HEAP_FIRST_BUCKET];
        while (subheap != NULL)
        {
            if (subheap->block_mask != HEAP_BUCKET_EMPTY)
            {
                start = (uint32_t*)(subheap + 1);
                end = start + (bucket * 32);

                if (((uint32_t*)ptr >= start) && ((uint32_t*)ptr < end))
                {
                    /* pointer is in this sub block somewhere */
                    /* Delete this allocation once bucket found */
                    if (kill_on_find)
                    {
                        offset = (uint32_t)(((uint32_t*)ptr) - start);

                        /* offset is how many unsigned ints into the data the pointer is */

                        offset /= bucket;       /* divide by unsigned int s per entry, offset is
                                           now 0..31 for bucket slot offset */
                        subheap->block_mask &= (~((uint32_t)1 << offset));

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

#ifdef HEAP_DEBUG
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
static void HeapGetMemStats(uint32_t *current_free_mem, uint32_t *largest_block_size,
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
#endif/* HEAP_DEBUG */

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
            DIAG_LOG_WARN(f_memman_logging_id,("SYSTEMUTIL_THR_MutexLock failed !!!\n"));
        }
        else
        {
            result = Memmgr_Alloc(tag,size);

#ifdef HEAP_DEBUG
            if(result == NULL)
            {
                HeapGetMemStats(&current_free_mem, &largest_block_size,tag);
                DIAG_LOG_ERROR( f_memman_logging_id,
                                ("Memmgr_Alloc Failed asked size = %ld \n current_free_mem = %lu  \n largest_block_size = %lu\n",
                                 size,current_free_mem,largest_block_size));
            }
#endif /* HEAP_DEBUG */
            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock(&tag->mutex))
            {
                DIAG_LOG_WARN(f_memman_logging_id,("SYSTEMUTIL_THR_MutexUnlock failed !!!\n"));
            }
        }
    }
    else
    {
        DIAG_LOG_WARN(f_memman_logging_id,("Invalid partition handle passed !!!\n"));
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

