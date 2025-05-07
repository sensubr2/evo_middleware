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
*  Task/Module Name    : GUI (gui heap)
*  File Name           : guiheap.c
*  Author              : R Barnes
*  Originated          : 
*
*  Description         : A simple "flat" heap implementation.
*                      : TEMPORARY
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   prakashk  $$Date:   Nov 03 2006 14:57:20  $
*
******************************************************************************/

/* Ansi Includes */
#include <stdlib.h>
#include <string.h>

/* General Includes */
#include "type.h"
#include "ucos.h"

/* Intermodule Includes */
#include "guiheap.h"

/* This is the size of the heap, in BYTES */
#if (defined ( FONTFUSION_USED ) || defined ( BORAZONEFONT_USED ) || defined (SINOTYPEFONT_USED) || defined(PANORAMA_FONT_USED))
#define GUI_HEAPSIZE     ((size_t)(280 * 1024))
#else
#define GUI_HEAPSIZE     ((size_t)(64 * 1024))
#endif

/* Memory Header */
typedef struct mem_header
{
    struct mem_header *next_m_head;
    size_t size;
} MEM_HEADER;


/* For heap, GUI_HEAPSIZE is defined in heap_int.h and defines the size of the heap. */
static void *gui_malloc_memory[GUI_HEAPSIZE / (size_t)sizeof(void*)];
static void *malloc_buffer_base = gui_malloc_memory;
static void *malloc_buffer_top  = gui_malloc_memory + (GUI_HEAPSIZE / ((size_t)sizeof(void *))); 

/* Head of list for free blocks in heap. */
static MEM_HEADER *malloc_free_list;

/* This flag is set when heap_initialise() has been called to stop it being re-entered. */
static int malloc_initialised = 0;
extern OS_EVENT* gui_mem_sem;

/* Prototypes */
static void gui_heap_initialise(void);
static MEM_HEADER* GuiFindBestPrevFreeSlot(size_t requested_blocks);
static BOOLEAN GuiValidateHeaderSpace(MEM_HEADER* ptr);
static MEM_HEADER* GuiValidateDataSpace(MEM_HEADER* mem_header, MEM_HEADER* neighbouring_free);
static MEM_HEADER* GuiGetNeighbouringFreeSlot(MEM_HEADER* mem_header);

/* Macros to simply do some pointer arithmatic */
#define MEM_ADDPTR(p, offset) ((MEM_HEADER *)((void **)(p) + (offset)))
#define MEM_SUBPTR(p, offset) ((MEM_HEADER *)((void **)(p) - (offset)))


/*******************************************************************************
 *
 *  Function Name : gui_heap_initialise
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
static void gui_heap_initialise(void)
{
    MEM_HEADER* free_block = (MEM_HEADER*)gui_malloc_memory;
    size_t size = GUI_HEAPSIZE / (size_t)sizeof(void *);
    
    /* Set up first MEM_HEADER for first free block */
    free_block->next_m_head = free_block;
    free_block->size = size;
    malloc_free_list = free_block;

    malloc_initialised = 1;
}


/*******************************************************************************
 *
 *  Function Name : GuiFindBestPrevFreeSlot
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
static MEM_HEADER* GuiFindBestPrevFreeSlot(size_t requested_blocks)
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
 *  Function Name : GUIMalloc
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
void *GUIMalloc(size_t size)
{
    void *requested_memory = NULL;
    MEM_HEADER *best_free_slot;
    MEM_HEADER *best_prev_free_slot;
    MEM_HEADER *requested_header = NULL;
    size_t requested_blocks;
    UBYTE err;

    if (size > 0)
    {
        requested_blocks = ((size + sizeof(MEM_HEADER) + sizeof(void *) - 1) / sizeof(void *));

        OSSemPend(gui_mem_sem, 0, &err);
        if (malloc_initialised == 0)
            gui_heap_initialise();  
    
        /* Find free block previous to the best fit */
        best_prev_free_slot = GuiFindBestPrevFreeSlot(requested_blocks);

        if (best_prev_free_slot != NULL)
        {
            /* Free block found.  Remove it from free block list and update neighbouring blocks */
            best_free_slot = best_prev_free_slot->next_m_head;

            if (best_free_slot->size <= (requested_blocks + (sizeof(MEM_HEADER) - 1) / sizeof(void *))) 
            {
                /*
                    Best fit block is a more or less exact fit.  we will have to remove it completely from
                    the free block list which involves updating the previous free block 
                */
                if (best_free_slot == best_free_slot->next_m_head) 
                {
                    OSSemPost(gui_mem_sem);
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

        OSSemPost(gui_mem_sem);

        if (requested_header != NULL)
        {
            /* Mangle pointer as it points to MEM_HEADER (i.e move offset += sizeof(MEM_HEADER)) */
            requested_memory = (void *)MEM_ADDPTR(requested_header, (sizeof(MEM_HEADER) / sizeof(void *)));
        }
    }

    return requested_memory;
}


/*******************************************************************************
 *
 *  Function Name : GuiValidateHeaderSpace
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
static BOOLEAN GuiValidateHeaderSpace(MEM_HEADER* ptr)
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
 *  Function Name : GuiValidateDataSpace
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
static MEM_HEADER* GuiValidateDataSpace(MEM_HEADER* mem_header, MEM_HEADER* neighbouring_free)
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
 *  Function Name : GuiGetNeighbouringFreeSlot
 *
 *  Description   : Returns previous *free* slot to slot represented by mem_header,
 *                  however, as the free memory list is a circular list, this could
 *                  also be to the logical right of the slot.
 *
 *  Parameters    : mem_header - Pointer to MEM_HEADER structure representing memory
 *                  allocated with GUIMalloc
 *
 *  Changes       : Nothing
 *
 *  Returns       : Pointer to the end of the data of block represented by mem_header
 *    
 ******************************************************************************/
static MEM_HEADER* GuiGetNeighbouringFreeSlot(MEM_HEADER* mem_header)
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
 *  Function Name : GUIFree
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
void GUIFree(void *memblock)
{
    MEM_HEADER *mem_header;
    MEM_HEADER *prev_free_slot;
    MEM_HEADER *memblock_end;
    UBYTE err;

    if ((malloc_initialised != 0) && (memblock != NULL))
    {

        /* Get pointer to memory header, generally starts 8 bytes before memory block */
        mem_header = MEM_SUBPTR(memblock, (sizeof(MEM_HEADER) / sizeof(void *)));
    
        if (GuiValidateHeaderSpace(mem_header) == TRUE)
        {
            OSSemPend(gui_mem_sem, 0, &err);
            prev_free_slot = GuiGetNeighbouringFreeSlot(mem_header);

            /* Validate data space and get pointer to data end */
            memblock_end = GuiValidateDataSpace(mem_header, prev_free_slot);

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
                
            }
            OSSemPost(gui_mem_sem);
        }
    }
}



/*******************************************************************************
 *
 *  Function Name : GUIMemsize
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
size_t GUIMemsize(void *memblock)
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
 *  Function Name : GUIRealloc
 *
 *  Description   : Function to resize a chunk of memory previously allocated with 
 *                : GUIMalloc().  Memory will most likely be physically moved during 
 *                : operation
 *
 *  Parameters    : ptr - Pointer to start of memory block allocated by GUIMalloc()
 *                : newsize - Desired size of memory in bytes
 *
 *  Changes       : Location of memory block.  
 *                : 'ptr' will no longer be a valid pointer
 *
 *  Returns       : void* pointer to resized memory block
 *    
 ******************************************************************************/
void* GUIRealloc(void* ptr, size_t newsize)
{
    void* result;

    result = GUIMalloc(newsize);
    if ((result != NULL) && (ptr != NULL))
    {
        size_t oldsize = GUIMemsize(ptr);

        newsize = GUIMemsize(result);   /* What you get may not be what you asked for */

        /*
            If old block is smaller than new, then only copy the old number of 
            bytes to new.  Otherwise, if the new block is smaller, only copy 
            up to 'newsize' bytes.
        */
        memcpy(result, ptr, oldsize < newsize?oldsize:newsize);
        GUIFree(ptr);
    }
    return result;
}

