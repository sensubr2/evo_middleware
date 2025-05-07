/*****************************************************************************
*  Copyright (c) 1995 - 2005  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in NDS Limited 
*  and may not be used except in accordance with the terms of the licence that you 
*  have entered into with NDS Limited. 
*  Use of this material without an express licence from NDS Limited shall be an  
*  infringement of copyright and any other intellectual property rights that may
*  be incorporated with this material.
******************************************************************************
*
*  Project Name        :    Closed Captioning
*  Task/Module Name    :    Memory Pool Manager
*  File Name           :    ccmpool.c
*  Author              :    Luc Kennedy-Lamb
*  Creation Date       :    Wed 8 June 2005
*
*  Description         :    Closed Captioning Memory Pool Manager
*
*                           The Memory Pool Manager looks after a pool of 
*                           re-usable memory buffers.  The pool operates
*                           faster than usual heap memory managers.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.8  $$Author:   charreta  $$Date:   Feb 23 2007 16:04:16  $
*
******************************************************************************/

#include <stdio.h>
#include <string.h>
#include "type.h"
#include "apitype.h"
#include "apixdbg.h"

#include "ccmpool.h"
#include "cctypes.h"
#include "ccdebug.h"
#include "guiheap.h"

#include <stdarg.h>
#include "coredbg.h"


/******************************************
 *
 * Macros
 *
 ******************************************/

/* Number of bytes to align memory allocations to. */
#define CC_MEMPOOL_ALIGNMENT    4

/* Used for debugging only */
/* #define CCMEMPOOL_DISABLED */


/******************************************
 *
 * Typedefs
 *
 ******************************************/


/******************************************
 *
 * Local Static Variables
 *
 ******************************************/



/******************************************
 *
 * Local Static Functions
 *
 ******************************************/




/****************************************************************************
 *
 *  Function Name : ccMemPoolInit
 *  Description   : Initialises a new memory pool.
 *                  The memory pool uses fixed length elements and a maximum
 *                  number of pre-allocated elements.
 *                  All data is memory aligned for faster access.
 *
 *  Arguments In  : pool            Pointer to the pool descriptor which is 
 *                                  to be initialised.
 *                  element_size    The byte size of each element.
 *                  num_elements    The maximum number of elements the pool
 *                                  is too support.
 *                   
 *  Modifies      : 
 *  Returns       : OK      Pool created and intialised successfully.
 *                  ERROR   Invalid parameters or initial alloc failure.
 *    
 ******************************************************************************/
STATUS ccMemPoolInit(CC_MEM_POOL *pool, size_t element_size, size_t num_elements)
{
    STATUS ret;

#ifdef CCMEMPOOL_DISABLED

    pool->element_size = element_size;
    ret = OK;

#else /* CCMEMPOOL_DISABLED */ 

    if ((pool != 0) && (element_size > 0) && (num_elements > 0))
    {
        /* Usage bitmap bytes is rounded up to the nearest alignment boundary */
        if ((num_elements % CC_MEMPOOL_ALIGNMENT) != 0)
        {
            pool->bitmap_bytes = (ULONG)num_elements + (CC_MEMPOOL_ALIGNMENT - ((ULONG)num_elements % CC_MEMPOOL_ALIGNMENT));
        }
        else
        {
            pool->bitmap_bytes = num_elements;
        }

        /* Element size is rounded up to the nearest alignment boundary. */
        if ((element_size % CC_MEMPOOL_ALIGNMENT) != 0)
        {
            element_size += CC_MEMPOOL_ALIGNMENT - (element_size % CC_MEMPOOL_ALIGNMENT);
        }
        pool->element_size = element_size;
        pool->num_elements = num_elements;

        /* Allocate the buffer */
        pool->buffer = (UBYTE*)GUIMalloc( (size_t) ((size_t)pool->bitmap_bytes + (element_size * num_elements)) );
        if (pool->buffer != 0)
        {
            /* Assign used bitmap and reset all entries to unused */
            (void)memset((void*)pool->buffer, 0, (int)pool->bitmap_bytes);

            /* Set fast access pointers to the base element 
             * and the last buffer byte */
            pool->buffer_element_base = pool->buffer + pool->bitmap_bytes;
            pool->buffer_end = pool->buffer_element_base + (element_size * num_elements) - 1;
            
            ret = OK;

            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccMemPoolInit","Created pool of %d elements * %d bytes", num_elements, element_size));
        }
        else
        {
            ret = ERROR;
        }
    }
    else
    {
        ret = ERROR;
    }

#endif /* CCMEMPOOL_DISABLED */ 

    return ret;
}


/****************************************************************************
 *
 *  Function Name : ccMemPoolMalloc
 *  Description   : Performs a memory allocation from the pool.
 *                  The request is satisfied from the pre-allocated pool 
 *                  unless there are no free elements.  If the pool is full
 *                  then the request is passed to GUIMalloc().
 *
 *  Arguments In  : pool            Pointer to the pool descriptor.
 *                   
 *  Modifies      : 
 *  Returns       : Pointer to the new memory block or NULL on error.
 *    
 ******************************************************************************/
void *ccMemPoolMalloc(CC_MEM_POOL *pool)
{
    UBYTE *ret = 0;

#ifdef CCMEMPOOL_DISABLED

    ret = (UBYTE*)GUIMalloc(pool->element_size);

#else /* CCMEMPOOL_DISABLED */ 

    if (pool != 0)
    {
        size_t i;

        for (i = 0; i < pool->num_elements; i++)
        {
            if (pool->buffer[i] == 0) /* Free? */
            {
                pool->buffer[i] = 1;  /* Flag used */
                ret = pool->buffer_element_base + (pool->element_size * i);
                
                CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccMemPoolMalloc","Pool malloced element[%d]", i));

                break;
            }
        }

        if (ret == 0)
        {
            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccMemPoolMalloc","Buffer full - using GUIMalloc()"));
            ret = (UBYTE*)GUIMalloc(pool->element_size);
        }
    }

#endif /* CCMEMPOOL_DISABLED */ 

    return (void*)ret;
}


/****************************************************************************
 *
 *  Function Name : ccMemPoolFree
 *  Description   : Frees a memory block previously allocated by a call to 
 *                  ccMemPoolMalloc.  If the memory block belonged to the pool
 *                  it is freed from the pool, otherwise the free request
 *                  gets passed to GUIFree().
 *
 *  Arguments In  : pool            Pointer to the pool descriptor.
 *                  ptr             Memory block pointer.
 *                   
 *  Modifies      : 
 *  Returns       : 
 *    
 ******************************************************************************/
void ccMemPoolFree(CC_MEM_POOL *pool, void *ptr)
{
#ifdef CCMEMPOOL_DISABLED

    GUIFree(ptr);

#else /* CCMEMPOOL_DISABLED */ 

    if ((pool != 0) && (ptr != 0))
    {
        /* Is the pointer within the pool memory buffer? */
        if (((UBYTE*)ptr >= pool->buffer_element_base) && ((UBYTE*)ptr <= pool->buffer_end))
        {
            size_t i = (size_t)((UBYTE*)ptr - pool->buffer_element_base) / pool->element_size;

            /* Flag element as unused */
            pool->buffer[i] = 0;
            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccMemPoolFree","Pool freed element[%d]", i));
        }
        else
        {
            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccMemPoolFree","Pointer out of range of pool - using GUIFree()"));
            GUIFree(ptr);
        }
    }

#endif /* CCMEMPOOL_DISABLED */ 
}


/****************************************************************************
 *
 *  Function Name : ccDynMemPoolInit
 *  Description   : Initialises a new dynamic memory pool.
 *                  The memory pool uses dynamic length elements and a maximum
 *                  number of possible elements.
 *
 *  Arguments In  : pool                    Pointer to the pool descriptor 
 *                                          which is to be initialised.
 *                  num_elements            The maximum number of elements the 
 *                                          pool is too support.
 *                  max_size_single_alloc   Specifies the maximum size for a
 *                                          single allocation, above which the
 *                                          allocation is made through 
 *                                          GUIMalloc().
 *                  max_size_total_alloc    Specifies the maximum size of all
 *                                          pool allocations.  If a new
 *                                          allocation would break this limit
 *                                          the the allocation is made through
 *                                          GUIMalloc().
 *                   
 *  Modifies      : 
 *  Returns       : OK      Pool created and intialised successfully.
 *                  ERROR   Invalid parameters or initial alloc failure.
 *    
 ******************************************************************************/
STATUS ccDynMemPoolInit(CC_DYN_MEM_POOL *pool, 
                        size_t num_elements,
                        size_t max_size_single_alloc, 
                        size_t max_size_total_alloc)
{
    STATUS ret;

#ifdef CCMEMPOOL_DISABLED

    ret = OK;

#else /* CCMEMPOOL_DISABLED */ 

    if ((pool != 0) 
        && (num_elements > 0) 
        && (max_size_single_alloc > 0) 
        && (max_size_total_alloc > 0))
    {
        pool->buffer = (CC_DYN_MEM_POOL_HDR*)GUIMalloc(sizeof(CC_DYN_MEM_POOL_HDR) * num_elements);

        if (pool->buffer != 0)
        {
            pool->num_elements = num_elements;
            pool->max_size_single_alloc = max_size_single_alloc;
            pool->max_size_total_alloc = max_size_total_alloc;
            pool->total_alloced = 0;
            (void)memset(pool->buffer, 0, sizeof(CC_DYN_MEM_POOL_HDR) * num_elements);
            ret = OK;

            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccDynMemPoolInit","Created pool of %d elements", num_elements));
        }
        else
        {
            ret = ERROR;
        }
    }
    else
    {
        ret = ERROR;
    }

#endif /* CCMEMPOOL_DISABLED */ 

    return ret;
}


/****************************************************************************
 *
 *  Function Name : ccDynMemPoolMalloc
 *  Description   : Performs a memory allocation from the pool.
 *                  The request is satisfied from existing pre-allocated pool 
 *                  unless there are no free elements.  If the pool is full
 *                  then the request is passed to GUIMalloc().
 *
 *  Arguments In  : pool            Pointer to the pool descriptor.
 *                  len             Byte length of the new allocation.
 *                   
 *  Modifies      : 
 *  Returns       : Pointer to the new memory block or NULL on error.
 *    
 ******************************************************************************/
void *ccDynMemPoolMalloc(CC_DYN_MEM_POOL *pool, size_t len)
{
    void *ret = 0;

#ifdef CCMEMPOOL_DISABLED

    ret = (UBYTE*)GUIMalloc(len);

#else /* CCMEMPOOL_DISABLED */ 

    if ((pool != 0) && (len > 0) && (len <= pool->max_size_single_alloc))
    {
        size_t i;
        size_t best_len = 0x7fffffff;
        size_t best_index = 0xffffffff;

        /* First, look for a header with an allocated, but free block */
        for (i = 0; i < pool->num_elements; i++)
        {
            /* Conditions for possible use:
             * 1. Block is allocated
             * 2. Block is not in use
             * 3. Block length is long enough
             * 4. Block length is smaller than any previous match */
            if ((pool->buffer[i].block != 0) 
                && (pool->buffer[i].used == 0)
                && (pool->buffer[i].len >= len)
                && (pool->buffer[i].len < best_len))
            {
                best_len = pool->buffer[i].len;
                best_index = i;
            }
        }

        /* Was a match found? */
        if (best_index != 0xffffffff)
        {
            pool->buffer[best_index].used = 1;
            ret = pool->buffer[best_index].block;
            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccDynMemPoolMalloc","Reused block[%d] len=%d to satisfy len=%d",
                        best_index, pool->buffer[best_index].len, len));
        }
        else
        {
            /* Next, look for an unused block header */
            if (pool->total_alloced + len <= pool->max_size_total_alloc)
            {
                for (i = 0; i < pool->num_elements; i++)
                {
                    if (pool->buffer[i].block == 0)
                    {
                        pool->buffer[i].block = (UBYTE*)GUIMalloc(len);
                        if (pool->buffer[i].block != 0)
                        {
                            ret = pool->buffer[i].block;
                            pool->buffer[i].used = 1;
                            pool->buffer[i].len = len;
                            pool->total_alloced += len;
                            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccDynMemPoolMalloc","Alloced block[%d] len=%d", i, len));
                            break;
                        }
                    }
                }
            }

            /* Still no match? */
            if (ret == 0)
            {
                /* Next, find the first unused block, which will be too small
                 * and reallocate it to something larger */
                for (i = 0; i < pool->num_elements; i++)
                {
                    if ((pool->buffer[i].block != 0)
                        && (pool->buffer[i].used == 0)
                        && (pool->total_alloced - pool->buffer[i].len + len <= pool->max_size_total_alloc))
                    {
                        pool->buffer[i].block = (UBYTE*)GUIRealloc(pool->buffer[i].block, len);
                        pool->total_alloced -= pool->buffer[i].len;
                        if (pool->buffer[i].block)
                        {
                            ret = pool->buffer[i].block;
                            pool->buffer[i].used = 1;
                            pool->buffer[i].len = len;
                            pool->total_alloced += len;
                            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccDynMemPoolMalloc","Re-alloced block[%d] to len=%d", i, len));
                        }
                        break;
                    }
                }

                /* If there is still no match then we shall fall through to 
                 * the GUIMalloc() at the end of this function */
            }
        }
    }

    if (ret == 0)
    {
        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccDynMemPoolMalloc","Buffer full - using GUIMalloc()"));
        ret = (UBYTE*)GUIMalloc(len);
    }

#endif /* CCMEMPOOL_DISABLED */ 

    return ret;
}


/****************************************************************************
 *
 *  Function Name : ccDynMemPoolFree
 *  Description   : Frees a memory block previously allocated by a call to 
 *                  ccDynMemPoolMalloc.  If the memory block belonged to the 
 *                  pool it is freed in the pool, otherwise the free request
 *                  gets passed to GUIFree().
 *
 *  Arguments In  : pool            Pointer to the pool descriptor.
 *                  ptr             Memory block pointer.
 *                   
 *  Modifies      : 
 *  Returns       : 
 *    
 ******************************************************************************/
void ccDynMemPoolFree(CC_DYN_MEM_POOL *pool, void *ptr)
{
    size_t i;

#ifdef CCMEMPOOL_DISABLED

    GUIFree(ptr);

#else /* CCMEMPOOL_DISABLED */ 

    /* Locate in the dynamic pool */
    for (i = 0; i < pool->num_elements; i++)
    {
        if (pool->buffer[i].block == ptr)
        {
            pool->buffer[i].used = 0;
            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccDynMemPoolFree","Freed block[%d]", i));
            break;
        }
    }

    /* If not found in the pool then free using GUIFree(). */
    if (i >= pool->num_elements)
    {
        GUIFree(ptr);
        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccDynMemPoolFree","Freed using GUIFree()"));
    }

#endif /* CCMEMPOOL_DISABLED */ 
}

