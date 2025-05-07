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
*  $Revision:   1.0  $$Author:   kennedyl  $$Date:   Jun 09 2005 11:17:30  $
*
******************************************************************************/

#ifndef __ccmpool_h__
#define __ccmpool_h__


/******************************************
 *
 * Macros
 *
 ******************************************/



/******************************************
 *
 * Typedefs
 *
 ******************************************/


/* Memory pool descriptor structure. */
typedef struct cc_mem_pool
{
    size_t element_size;        /* Byte size of each element */
    size_t num_elements;        /* Number of elements in the pool */
    ULONG bitmap_bytes;         /* Number of bytes in the used bitmap area */
    UBYTE *buffer;              /* Single buffer for the pool
                                 * This is split in two sections:
                                 * [buffer_end] - Last byte in buffer
                                 * ...
                                 * [buffer_element_base] - First element[0]
                                 * ...
                                 * [buffer] - Start of used bitmap
                                 */
    UBYTE *buffer_end;          /* Pointer to last byte in the buffer */
    UBYTE *buffer_element_base; /* Pointer to the first element[0] in buffer */

} CC_MEM_POOL;


/* Dynamic memory pool header structure */
typedef struct cc_dyn_mem_pool_hdr
{
    UBYTE used;
    size_t len;     /* Block length */
    UBYTE *block;   /* Block pointer */

} CC_DYN_MEM_POOL_HDR;


/* Dynamic memory pool descriptor structure. */
typedef struct cc_dyn_mem_pool
{
    size_t num_elements;        /* Number of elements in the pool */
    size_t max_size_single_alloc;/* The maximum size of a single allocation
                                 * before GUIMalloc() is called instead. 
                                 * This stops very large allocations being
                                 * cached in the pool. */
    size_t max_size_total_alloc;/* The maximum size of all allocations
                                 * before GUIMalloc() is called instead. 
                                 * This stops too much memory being
                                 * cached in the pool. */
    CC_DYN_MEM_POOL_HDR *buffer;/* Array of dynamic block headers */
    size_t total_alloced;       /* Current byte total of all allocations */

} CC_DYN_MEM_POOL;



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
extern STATUS ccMemPoolInit(CC_MEM_POOL *pool, size_t element_size, size_t num_elements);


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
extern void *ccMemPoolMalloc(CC_MEM_POOL *pool);


/****************************************************************************
 *
 *  Function Name : ccMemPoolFree
 *  Description   : Frees a memory block previously allocated by a call to 
 *                  ccMemPoolMalloc.  If the memory block belonged to the pool
 *                  it is freed in the pool, otherwise the free request
 *                  gets passed to GUIFree().
 *
 *  Arguments In  : pool            Pointer to the pool descriptor.
 *                  ptr             Memory block pointer.
 *                   
 *  Modifies      : 
 *  Returns       : 
 *    
 ******************************************************************************/
extern void ccMemPoolFree(CC_MEM_POOL *pool, void *ptr);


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
extern STATUS ccDynMemPoolInit(CC_DYN_MEM_POOL *pool, 
                               size_t num_elements,
                               size_t max_size_single_alloc, 
                               size_t max_size_total_alloc);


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
extern void *ccDynMemPoolMalloc(CC_DYN_MEM_POOL *pool, size_t len);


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
extern void ccDynMemPoolFree(CC_DYN_MEM_POOL *pool, void *ptr);


#endif /* __ccmpool_h__*/
