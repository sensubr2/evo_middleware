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
*  Task/Module Name    : Compacting Memory Manager (heap)
*  File Name           : heap.c
*  Author              : Steve Coul
*  Originated          :
*
*  Description         : A simple "flat" heap implementation.
*                      : TEMPORARY
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.9  $$Author:   aravindan  $$Date:   May 09 2006 11:26:20  $
*
******************************************************************************/

/* ANSI includes */
#include <stdlib.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apicdb.h"

/* Intermodule includes */
#include "coredbg.h"

/* Intra-module includes */
/*  CQ976236-Removal of Compilation Warnings */
/* #include "cdbcomn.h" */
#include "sqliteInt.h"

/* CQ1110797: Removal of compilation/linker error */
//#include "cmi_cmm.h"

#define CDB_INTERNAL_MEMORY                 (1*1024*1024) //(768*1024) /* 200KB */

/* Constants for bucket allocation */
#define FIRST_BUCKET    (1)
#define LAST_BUCKET     (14)

#define BUCKET_FULL     (0xFFFFFFFF)
#define BUCKET_EMPTY    (0x00000000)

#define PRESERVE_ALLOCATION 0
#define DELETE_ALLOCATION 1

/*
  If there are changes to the values of SQLITE_HEAPSIZE, the Legacy
  Interactive Team must be notified, as the simulator depends on
  these.
 */
/* This is the size of the heap, in BYTES */

#ifndef CDB_MAX_MEMORY_ALLOCATED
#define CDB_MAX_MEMORY_ALLOCATED 0
#endif

#ifndef PCDB_MAX_MEMORY_ALLOCATED
#define PCDB_MAX_MEMORY_ALLOCATED 0
#endif

#define SQLITE_HEAPSIZE ( CDB_MAX_MEMORY_ALLOCATED + CDB_INTERNAL_MEMORY + PCDB_MAX_MEMORY_ALLOCATED)

#ifdef DEBUG_MEM_POISON
/*
    This is for debug memsets (IE setting
    allocated/deallocated memory to known values)
*/
#define MEMORY_EMPTY 0xfa
#define MEMORY_ALLOCATED 0xdd
#define MEMORY_DELETED 0xee

#endif


/* Used by bucket heap implementation */
typedef struct sub_block
{
    struct sub_block* previous;
    struct sub_block* next;
    ULONG  block_mask;
} SUB_BLOCK;


/* Memory Header */
typedef struct mem_header
{
    struct mem_header *next_m_head;
    size_t size;
} MEM_HEADER;


/* For heap, SQLITE_HEAPSIZE is defined in heap_int.h and defines the size of the heap. */
static void *malloc_memory[SQLITE_HEAPSIZE / (size_t)sizeof(void*)];
static void *malloc_buffer_base = malloc_memory;
static void *malloc_buffer_top  = malloc_memory + (SQLITE_HEAPSIZE / ((size_t)sizeof(void *)));

/* Head of list for free blocks in heap. */
static MEM_HEADER *malloc_free_list;

/* This flag is set when heap_initialise() has been called to stop it being re-entered. */
static int malloc_initialised = 0;

/*CQ773288*/
OS_EVENT* sql_mem_semaphore;

/* For bucket heap implementation */
static SUB_BLOCK* bucket_list[LAST_BUCKET - FIRST_BUCKET + 2];   /* List of buckets */

/* Prototypes */
static void heap_initialise(void);
static MEM_HEADER* FindBestPrevFreeSlot(size_t requested_blocks);
static BOOLEAN ValidateHeaderSpace(MEM_HEADER* ptr);
static MEM_HEADER* ValidateDataSpace(MEM_HEADER* mem_header, MEM_HEADER* neighbouring_free);
static MEM_HEADER* GetNeighbouringFreeSlot(MEM_HEADER* mem_header);
static void *HeapMalloc(size_t size);
static void HeapFree(void *memblock);
static size_t HeapMemsize(void *memblock);
static void* BucketMalloc(ULONG bucket);
static ULONG FindBucketForPointer(void *ptr, BOOLEAN kill_on_find);

/* Macros to simply do some pointer arithmatic */
#define MEM_ADDPTR(p, offset) ((MEM_HEADER *)((void **)(p) + (offset)))
#define MEM_SUBPTR(p, offset) ((MEM_HEADER *)((void **)(p) - (offset)))

/* Rounds 'a' up to the nearest 4 byte boundery */
#define ALIGNED(a)  (((a + 3) / 4) * 4)

/*******************************************************************************
 *
 *  Function Name : heap_initialise
 *
 *  Description   : Internal routine to initialise heap memory pool, fills memory
 *                  with tag value 0x0FA and creates a free-list entry for all
 *                  available memory.
 *
 *  Parameters    : None
 *
 *  Changes       : Unused memory to MEMORY_EMPTY.  malloc_free_list set to first entry.
 *
 *  Returns       : None
 *
 ******************************************************************************/
static void heap_initialise(void)
{
    USHORT i;
    MEM_HEADER* free_block = (MEM_HEADER*)malloc_memory;
    size_t size = SQLITE_HEAPSIZE / (size_t)sizeof(void *);

#ifdef DEBUG_MEM_POISON
    memset(malloc_memory, MEMORY_EMPTY, SQLITE_HEAPSIZE);
#endif

    /* Set up first MEM_HEADER for first free block */
    free_block->next_m_head = free_block;
    free_block->size = size;
    malloc_free_list = free_block;

    /* Bucket initialisation. */
    for (i = FIRST_BUCKET ; i <= LAST_BUCKET; i++)
    {
       bucket_list[i - FIRST_BUCKET] = NULL;
    }

    malloc_initialised = 1;

    sql_mem_semaphore = OSSemCreate(1);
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
static MEM_HEADER* FindBestPrevFreeSlot(size_t requested_blocks)
{
    MEM_HEADER *next_slot;
    MEM_HEADER *best_prev_free_slot = NULL;
    MEM_HEADER *current_slot = malloc_free_list;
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
    } while (current_slot != malloc_free_list);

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
static void *HeapMalloc(size_t size)
{
    void *requested_memory;
    MEM_HEADER *best_free_slot;
    MEM_HEADER *best_prev_free_slot;
    MEM_HEADER *requested_header = NULL;
    size_t requested_blocks;

    requested_blocks = ((size + sizeof(MEM_HEADER) + sizeof(void *) - 1) / sizeof(void *));

    /* Find free block previous to the best fit */
    best_prev_free_slot = FindBestPrevFreeSlot(requested_blocks);

    if (best_prev_free_slot != NULL)
    {
        /* Free block found.  Remove it from free block list and update neighbouring blocks */
        best_free_slot = best_prev_free_slot->next_m_head;

        if (best_free_slot->size <= (requested_blocks + ((size_t)sizeof(MEM_HEADER) - 1) / (size_t)sizeof(void *)))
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
            requested_header = MEM_ADDPTR(best_free_slot, best_free_slot->size);
        }

        /* For new block, set its new memory header in its new position */
        requested_header->size = requested_blocks;
        requested_header->next_m_head = NULL;
        malloc_free_list = best_prev_free_slot;
    }

    if (requested_header != NULL)
    {

        /* Mangle pointer as it points to MEM_HEADER (i.e move offset += sizeof(MEM_HEADER)) */
        requested_memory = (void *)MEM_ADDPTR(requested_header, (sizeof(MEM_HEADER) / sizeof(void *)));

#ifdef DEBUG_MEM_POISON
        memset(requested_memory, MEMORY_ALLOCATED, (size_t)size);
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
 *  Description   : Check validity MEM_HEADER pointer
 *
 *  Parameters    : ptr - Pointer to MEM_HEADER struct.
 *
 *  Changes       : Nothing
 *
 *  Returns       : TRUE if valid, FALSE otherwise
 *
 ******************************************************************************/
static BOOLEAN ValidateHeaderSpace(MEM_HEADER* ptr)
{
    BOOLEAN result = TRUE;

    if ((ptr < (MEM_HEADER *)malloc_buffer_base) ||
        (ptr >= (MEM_HEADER *)malloc_buffer_top))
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
 *                  HeapMalloc.  Performs the following checks against
 *                  'mem_header' and its next free block.
 *
 *  Parameters    : mem_header - Pointer to MEM_HEADER structure representing memory
 *                  allocated with HeapMalloc
 *                  neighbouring_free - Free block before this block.  Use
 *                  GetNeighbouringFreeSlot().
 *
 *  Changes       : Nothing
 *
 *  Returns       : Pointer to the end of the data of block represented by mem_header
 *
 ******************************************************************************/
static MEM_HEADER* ValidateDataSpace(MEM_HEADER* mem_header, MEM_HEADER* neighbouring_free)
{
    MEM_HEADER* memblock_end;

    memblock_end = MEM_ADDPTR(mem_header, mem_header->size);

    if (memblock_end > (MEM_HEADER *)malloc_buffer_top)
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
 *  Parameters    : mem_header - Pointer to MEM_HEADER structure representing memory
 *                  allocated with HeapMalloc
 *
 *  Changes       : Nothing
 *
 *  Returns       : Pointer to the end of the data of block represented by mem_header
 *
 ******************************************************************************/
static MEM_HEADER* GetNeighbouringFreeSlot(MEM_HEADER* mem_header)
{

    MEM_HEADER* prev_free_slot = malloc_free_list;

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
static void HeapFree(void *memblock)
{
    MEM_HEADER *mem_header;
    MEM_HEADER *prev_free_slot;
    MEM_HEADER *memblock_end;
#ifdef DEBUG_MEM_POISON
    size_t size;
#endif

    if (malloc_initialised && memblock)
    {

        /* Get pointer to memory header, generally starts 8 bytes before memory block */
        mem_header = MEM_SUBPTR(memblock, (sizeof(MEM_HEADER) / sizeof(void *)));

#ifdef DEBUG_MEM_POISON     /* Work out size for debugging here as mem_header will change */
        size = ((mem_header->size * sizeof(void *)) - sizeof(MEM_HEADER));
#endif

        if (ValidateHeaderSpace(mem_header) == TRUE)
        {
            prev_free_slot = GetNeighbouringFreeSlot(mem_header);

            /* Validate data space and get pointer to data end */
            memblock_end = ValidateDataSpace(mem_header, prev_free_slot);

            if (memblock_end != NULL)
            {

                /* Now merge block we are free'ing into a neighbouring free block, if possible */
                if (MEM_ADDPTR(prev_free_slot, prev_free_slot->size) == mem_header)
                {
                    /*
                        Neighbouring free slot was on the 'left' of slot to free.  Join them to make
                        one free area if possible
                    */
                    prev_free_slot->size += mem_header->size;
                    mem_header = prev_free_slot;
                }
                /* CQ: 01481851, handling double free, if the memory_header falls within the prev_free_slot
                    we just return without making any changes in the data structure */
                else if((MEM_ADDPTR(prev_free_slot, prev_free_slot->size) > mem_header) && (prev_free_slot <= mem_header))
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

                malloc_free_list = mem_header;

#ifdef DEBUG_MEM_POISON
                memset(memblock, MEMORY_DELETED, size);
#endif
            }
        }
    }
}



/*******************************************************************************
 *
 *  Function Name : HeapMemsize (Formally APIMemsize)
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
    MEM_HEADER *mhead;

    /* Get memory header, and return size minus the size of the memory header */
    mhead = MEM_SUBPTR(memblock, (sizeof(MEM_HEADER) / sizeof(void *)));
    size = ((mhead->size * sizeof(void *)) - sizeof(MEM_HEADER));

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
 *  Returns       : Pointer to offset within SUB_BLOCK.  The memory available to
 *                  caller will be 4 * bucket bytes.
 *
 ******************************************************************************/
static void* BucketMalloc(ULONG bucket)
{
    void* result = NULL;
    ULONG usebit = 1;
    ULONG* mem_location;
    ULONG slot = bucket - FIRST_BUCKET;
    SUB_BLOCK* subblock = bucket_list[slot];

    /* Search for a sub heap which is unused within 'bucket' specified */
    while ((subblock != NULL) && (subblock->block_mask == BUCKET_FULL))
    {
        subblock = subblock->next;
    }

    if (subblock == NULL)
    {
        /*
            No space in any defined subblocks for this bucket, try and create a new subblock,
            which should be 32 x the size of the initial allocation.

            Allocation should look like
            sizeof(SUB_BLOCK) + (32 * (bytes requested))
        */
        subblock = (SUB_BLOCK*) HeapMalloc((size_t) (sizeof(SUB_BLOCK) + (32 * bucket * sizeof(ULONG))));
        if (subblock != NULL)
        {
            /*
                Malloc was OK, maintain integrity of allocation list.  New allocations
                become the HEAD of the list
            */
            subblock->previous = NULL;
            subblock->next = bucket_list[slot];
            if (subblock->next)
            {
                subblock->next->previous = subblock;
            }
            bucket_list[slot] = subblock;

            subblock->block_mask = BUCKET_EMPTY;
        }
    }

    if (subblock != NULL)
    {
        /*
            We have a bucket for the size of this data, see if there is any free
            spaces in the bucket by checking the block mask
        */
        mem_location = (ULONG*)(subblock + 1);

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
static ULONG FindBucketForPointer(void *ptr, BOOLEAN kill_on_find)
{
    ULONG result = (ULONG)-1;
    ULONG bucket;
    SUB_BLOCK* subheap;
    ULONG* start;                   /* Start of data within sub heap */
    ULONG* end;                     /* End of data within sub heap */
    ULONG offset;

    /* For each bucket */
    for (bucket = FIRST_BUCKET; bucket <= LAST_BUCKET; bucket++)
    {
        subheap = bucket_list[bucket - FIRST_BUCKET];
        while (subheap != NULL)
        {
            if (subheap->block_mask != BUCKET_EMPTY)
            {
                start = (ULONG*)(subheap + 1);
                end = start + (bucket * 32);

                if (((ULONG*)ptr >= start) && ((ULONG*)ptr < end))
                {
                    /* pointer is in this sub block somewhere */
                    /* Delete this allocation once bucket found */
                    if (kill_on_find)
                    {
                        offset = (ULONG)(((ULONG*)ptr) - start);

                        /* offset is how many unsigned ints into the data the pointer is */

                        offset /= bucket;       /* divide by unsigned int s per entry, offset is
                                           now 0..31 for bucket slot offset */
                        subheap->block_mask &= (~((ULONG)1 << offset));

                        if (subheap->block_mask == BUCKET_EMPTY)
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

                            if (bucket_list[bucket - FIRST_BUCKET] == subheap)
                            {
                                bucket_list[bucket - FIRST_BUCKET] = subheap->next;
                            }
                            HeapFree((void*)subheap);
                        }
                    }

                    result = bucket;
                    break;
                }

            }
            subheap = subheap->next;
        }
        if (result != (ULONG)-1)
        {
            break;
        }
    }

    return result;
}




/*******************************************************************************
 *
 *  Function Name : SqliteMalloc
 *
 *  Description   : Function to allocate a chunk of memory at a given size.
 *
 *  Parameters    : size - Size in bytes of desired memory block
 *
 *  Changes       : If a bucket is used, the subblock list will change, otherwise
 *                : the standard heap will change to reflect the new memory.
 *
 *  Returns       : Pointer to memory block allocated
 *
 ******************************************************************************/
void* SqliteMalloc(size_t size)
{
    void* result = NULL;
    ULONG bucket;
    UBYTE err = 0;

    if (!malloc_initialised)
    {
        heap_initialise();
    }

    /*CQ773288*/
    OSSemPend (sql_mem_semaphore, 0, &err);

    if (size > 0)
    {
        size = ALIGNED(size);

        /*
            If this is a small allocation, then use bucket allocation.
            Different size allocations go into different buckets.

            Sizes 4 to 56 (size / 4 = bucket to use) bytes will use bucket
            allocation.  size is always a multiple of 4 (4 byte bounderies)
        */
        bucket = (ULONG)(size / sizeof(ULONG));
        if ((bucket >= FIRST_BUCKET) && (bucket <= LAST_BUCKET))
        {
            result = BucketMalloc(bucket);
        }

        /*
            If the size is not suitable for a bucket or there is no
            bucket space (>56 bytes)
        */
        if (result == NULL)
        {
            /* Use the default heap allocation */
            result = HeapMalloc(size);
        }
    }

    /*CQ773288*/
    OSSemPost (sql_mem_semaphore);

    return result;
}

/*******************************************************************************
 *
 *  Function Name : SqliteFree
 *
 *  Description   : Function to free a chunk of memory previously allocated with
 *                : APIMalloc().
 *
 *  Parameters    : ptr - Pointer to start of memory block allocated by APIMalloc()
 *
 *  Changes       : 'ptr' becomes an invalid pointer
 *
 *  Returns       : Nothing
 *
 ******************************************************************************/
void SqliteFree(void* ptr)
{
    UBYTE err = 0;

    /*CQ773288*/
    OSSemPend (sql_mem_semaphore, 0, &err);

    if (ptr != NULL)
    {
        if (FindBucketForPointer(ptr, (BOOLEAN)DELETE_ALLOCATION) == (ULONG)-1)
        {
            /* Default free */
            HeapFree(ptr);
        }
    }
    /*CQ773288*/
    OSSemPost (sql_mem_semaphore);
}

/*******************************************************************************
 *
 *  Function Name : SqliteMemsize
 *
 *  Description   : Function to determine the size of a chunk of memory previously
 *                : allocated with APIMemsize().
 *
 *  Parameters    : ptr - Pointer to start of memory block allocated by APIMalloc()
 *
 *  Changes       : Nothing
 *
 *  Returns       : Size in bytes of memory pointer to by 'ptr'
 *
 ******************************************************************************/
size_t SqliteMemsize(void* ptr)
{
    size_t result = 0;
    ULONG bucket;
    UBYTE err = 0;

    /*CQ773288*/
    OSSemPend (sql_mem_semaphore, 0, &err);

    if (ptr != NULL)
    {
        bucket = FindBucketForPointer(ptr, (BOOLEAN)PRESERVE_ALLOCATION);

        if (bucket == (ULONG)-1)
        {
            /* memory wasnt allocated using bucket allocation, return normal memsize */
            result = HeapMemsize(ptr);
        }
        else
        {
            /* return the bucket 'block' size */
            result = (size_t) bucket * sizeof(ULONG);
        }
    }
    /*CQ773288*/
    OSSemPost (sql_mem_semaphore);

    return result;
}

/*******************************************************************************
 *
 *  Function Name : SqliteRealloc
 *
 *  Description   : Function to resize a chunk of memory previously allocated with
 *                : APIMalloc().  Memory will most likely be physically moved during
 *                : operation
 *
 *  Parameters    : ptr - Pointer to start of memory block allocated by APIMalloc()
 *                : newsize - Desired size of memory in bytes
 *
 *  Changes       : Location of memory block.
 *                : 'ptr' will no longer be a valid pointer
 *
 *  Returns       : void* pointer to resized memory block
 *
 ******************************************************************************/
void* SqliteRealloc(void* ptr, size_t newsize)
{
    void* result;

    result = SqliteMalloc(newsize);
    if ((result != NULL) && (ptr != NULL))
    {
        size_t oldsize = SqliteMemsize(ptr);

        newsize = SqliteMemsize(result);   /* What you get may not be what you asked for */

        /*
            If old block is smaller than new, then only copy the old number of
            bytes to new.  Otherwise, if the new block is smaller, only copy
            up to 'newsize' bytes.
        */
        memcpy(result, ptr, oldsize < newsize?oldsize:newsize);
        SqliteFree(ptr);
    }
    return result;
}

void* ZLibMalloc(size_t size)
{
	return (void*)APIPseudoMalloc(size);
}

void *ZLibCalloc(size_t nelem, size_t elem_size)
{
	void *ptr;
	ptr = (void*)APIPseudoMalloc(nelem * elem_size);
	if (ptr)
		memset (ptr, 0, nelem * elem_size);
	return ptr;
}

void ZLibFree(void* ptr)
{
	APIPseudoFree(ptr);
}




