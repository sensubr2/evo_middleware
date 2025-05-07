/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Phase One API
*  Task/Module Name    :    GUI
*  File Name           :
*  Author              :    Peter Rogers
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.5  $$Author:   BODENA  $$Date:   Mar 23 2000 12:28:08  $
*
******************************************************************************/

/* Memory Pools */
/* Memory pools break down a block of supplied memory into smaller chunks of specified size.    */
/* The chunks are formed into a linked list of free areas.                                      */
/* When an area is allocated, a free chunk is found (the front of the list)                     */
/* a pointer to the  whole memory space is supplied                                             */
/* the next chunk becomes the front of the queue.                                               */
/* The POOL retains the pointer to the next free block.                                         */
/* When memory is returned to the POOL, the block is added to the front of the queue for reuse. */
#include "type.h"
#include "apitype.h"

#include "guicfg.h"
#include "guipool.h"

static POOL mempool[NUM_POOLS];

/* Public Functions */

/***********************************************************************************************
 *
 * Function Name:   CreatePool  
 * Description:     Creates a pool of memory.  A memory pool is a number of blocks of memory
 *                  of specified size. If an invalid memory location for creation of the 
 *                  pool is supplied then the function fails. The next pool that is not 
 *                  already in use is then found, although in this case there is only one 
 *                  pool available. It must be assumed that memory must have been previously
 *                  cleared to zero otherwise the value of pool[i].in_use is initially 
 *                  unknown.  
 *                  The structure variables for the pool are set up.  For each block within
 *                  the pool, the first bytes are set to be a pointer to the next block.
 *                  The last block is set to point to NULL.  The location of the pool 
 *                  structure is returned. This has the effect of setting up a global 
 *                  variable which points to the pool memory used for objects.
 *      
 *
 * Parameters:  
 *      mem         : the memory that is to be used for the pool.   
 *      block_size  : the size of each block in the pool.      
 *      num_blocks  : the number of blocks that can be used from the supplied memory.          
 *      pool        : POOL reference to be used in all future references to memory blocks.
 *
 * Changes:                                                                        
 *      mem
 *      pool
 *
 * Returns:         
 *      status      : ERROR, OK
 *
 **********************************************************************************************/
STATUS CreatePool(void *mem, USHORT block_size, USHORT num_blocks, POOL **ret_pool)
{
    USHORT i,j;
    void **p1, **p2;

    if(!mem)
        return(ERROR);

    for(i=0; i<NUM_POOLS; i++)
    {
        if(!(mempool[i].in_use))
        {
            mempool[i].in_use = TRUE;
            mempool[i].block_size = block_size;
            mempool[i].free_block = mem;

            for(j=0; j<(num_blocks-1)*block_size; j+=block_size)
            {
                /* set each block to have first bytes be a pointer to the next block */
                p1 = (void**)(((UBYTE*)mem) + j);
                p2 = (void**)(((UBYTE*)mem) + j + block_size);

                *p1 = p2;
            }
            /* set last block to be null */
            *p2 = NULL;
            *ret_pool = &mempool[i];
            return(OK);
        }
#ifdef _DEBUG
        /* counter to find out if we are loosing resources */
        mempool[i].pool_block_counter = 0;
#endif
    }

    return(ERROR);
}

/* Delete Pool                                                                                  */
/* Called when a pool is no longer required/                                                    */
/* Prototype                                                                                    */
/* STATUS DeletePool(POOL *pool);                                                               */
/* Parameters                                                                                   */
/* � pool                                                                                       */
/* Return                                                                                       */
/* � OK                                                                                         */
STATUS DeletePool(POOL *pool)
{
    if(!pool)
    {
        return(ERROR);
    }

    pool->in_use = FALSE;
    return(OK);
}

/***********************************************************************************************
 *
 * Function Name:   GetPoolMemoryBlock
 * Description:     Allocates a block of memory from the pool.If an invalid pool pointer or
 *                  the pool has not been created then fail.  If too much memory is asked 
 *                  for then fail.  Otherwise get the pointer to the current free block.  
 *                  Reset the POOL structure element to point to the next free block.  
 *                  Return a pointer to the current pool block to use.
 *
 *
 * Parameters:      
 *      pool        : The pool to allocate from.
 *      mem_size    : Size of memory to be allocated.
 *
 * Changes:
 * Returns:
 *      A pointer to the allocated memory block or NULL if none able to be allocated            
 *
 **********************************************************************************************/
void *GetPoolMemoryBlock(POOL *pool, USHORT mem_size)
{
    void *temp;

    if(!pool)
    {
        return(NULL);
    }
    if(!pool->in_use)
    {
        return(NULL);
    }

    if(pool->free_block)
    {
        if(mem_size > pool->block_size) /* asking for too much memory */
        {
            return(NULL);
        }
        temp = pool->free_block;
        pool->free_block = *((void **)(pool->free_block));

#ifdef _DEBUG
        /* counter to find out if we are loosing resources */
        pool->pool_block_counter++;
#endif
        return(temp);
    }
    else /* no free blocks */
    {
        return(NULL);
    }
}

/* Free Memory Block                                                                            */
/* Used to return a memory block to a pool.                                                     */
/* Prototype                                                                                    */
/* STATUS FreePoolMemoryBlock(POOL *pool, void *mem);                                           */
/* Parameters                                                                                   */
/* � pool : the pool to give the memory back to.                                                */
/* � mem : the memory to give back                                                              */
/* Return                                                                                       */
/* � OK                                                                                         */
STATUS FreePoolMemoryBlock(POOL *pool, void *mem)
{
    if(!pool->in_use)
    {
        return(ERROR);
    }
    if(!mem)
    {
        return(ERROR);
    }

    *((void**)mem) = pool->free_block;
    pool->free_block = mem;

#ifdef _DEBUG
    /* counter to find out if we are loosing resources */
    pool->pool_block_counter--;
#endif
    return(OK);
}

/* TAG Memory                                                                                   */
/* TAG memory is an extra layer on top of memory allocation                                     */
/* to insulate the application from actual memory used.                                         */
/* This allows the application to handle dynamic memory,                                        */
/* but still allows the core to either move memory,                                             */
/* while retaining the validity of the TAG and/or to ensure memory protection                   */
/* (the application only uses its own memory).                                                  */
/* This implementation does not support moving of memory by the core,                           */
/* but offers an interface that would permit this in the future.                                */

/* Header Definition                                                                            */
typedef struct
{
    USHORT tag_type;
    POOL *pool;
} TAG_HEADER;



/***********************************************************************************************
 *
 * Function Name:   GetTagMemoryBlock()
 * Description:     Gets a block of memory from the pool and assigns it a tag.  Sets up the tag 
 *                  header to point to the pool and sets the 'tag_type' to that specified.
 *
 * Parameters:      POOL    *pool
 *                  USHORT  mem_size
 *                  USHORT  tag_type
 *
 * Changes:
 * Returns:         TAG     tag_header or NULL
 *
 **********************************************************************************************/
                                                                                     

TAG GetTagMemoryBlock(POOL *pool, USHORT mem_size, USHORT tag_type)
{
    TAG_HEADER *tag_header;

    if((tag_header = GetPoolMemoryBlock(pool, (USHORT)(mem_size+sizeof(TAG_HEADER)))) == NULL)
    {
        return(NULL);
    }

    tag_header->pool = pool;
    tag_header->tag_type = tag_type;

    return(tag_header);
}


/***********************************************************************************************
 *
 * Function Name:   LocateTagMemory()
 * Description:     Using the tag value provided, validates that the type of object found is as 
 *                  specified by the 'tag_type' parameter, and if so returns the start location 
 *                  of the required block of memory. Valid type are either an OBJECT or a LIST.
 *                      The tag header is stored at the top of the memory block, so the location 
 *                  of memory that is available for use is : (the tag memory start + the 
 *                  size of the tag header structure).
 *
 * Parameters:      TAG     tag 
 *                  USHORT  tag_type
 *
 * Changes:
 * Returns:         void*  (NULL or start location of memory to use)
 *
 **********************************************************************************************/
 
void *LocateTagMemory(TAG tag, USHORT tag_type)
{                                             

    if(tag)
    {
        /* Check tag header is of correct type */ 
        
        if (((TAG_HEADER*)tag)->tag_type == tag_type)
        {
            return(((UBYTE*)tag)+sizeof(TAG_HEADER));
        }
        else
        {
            return(NULL);
        }
    }
    
    return(NULL);
}


/***********************************************************************************************
 *
 * Function Name:   FreeTagMemory()
 * Description:     Used to free the memory associated with the given TAG. 
 *                  After validating the tag (as not NULL) the tag_type field is (re)initialised
 *                  and then FreePoolMemoryBlock() is called to free the memory area.
 * Parameters:      TAG     tag
 *
 * Changes:
 * Returns:         STATUS - result from FreePoolMemoryBlock() or ERROR
 *
 **********************************************************************************************/


STATUS FreeTagMemory(TAG tag)
{
    if(tag)
    {                                    
        ((TAG_HEADER*)tag)->tag_type = 0;
        return(FreePoolMemoryBlock(((TAG_HEADER*)tag)->pool, tag));
    }
    else
    {
        return(ERROR);
    }
}



