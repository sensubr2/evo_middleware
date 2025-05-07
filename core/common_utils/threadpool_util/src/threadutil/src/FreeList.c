/*******************************************************************************
 *
 * Copyright (c) 2000-2003 Intel Corporation
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * - Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 * - Redistributions in binary form must reproduce the above copyright notice,
 * this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
 * - Neither name of Intel Corporation nor the names of its contributors
 * may be used to endorse or promote products derived from this software
 * without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL INTEL OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 ******************************************************************************/
#include <stdint.h>

#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "system_common.h"

#include "threadpool_log.h"
#include "threadpool_api.h"
#include "threadpool_int.h"

/****************************************************************************
 * Function: THREADPOOL_INT_FreeListInit
 *
 *  Description:
 *      Initializes Free List. Must be called first.
 *      And only once for FreeList.
 *  Parameters:
 *      pool_handle - a valid pool handle.
 *      free_list  - must be valid, non null, pointer to a linked list.
 *      size_t -     size of elements to store in free list
 *      maxFreeListSize - max size that the free list can grow to
 *                        before returning memory to O.S.
 *  Returns:
 *      0 on success. Nonzero on failure.
 *      Always returns 0.
 *****************************************************************************/
int
THREADPOOL_INT_FreeListInit( THREADPOOL_API_POOLHANDLE pool_handle,
              FreeList * free_list,
              size_t elementSize,
              int maxFreeListLength )
{
    assert( free_list != NULL );

    if( (free_list == NULL) )
        return EINVAL;

    free_list->element_size = elementSize;
    free_list->maxFreeListLength = maxFreeListLength;
    free_list->head = NULL;
    free_list->freeListLength = 0;
    return 0;
}

/****************************************************************************
 * Function: THREADPOOL_INT_FreeListAlloc
 *
 *  Description:
 *      Allocates chunk of set size.
 *      If a free item is available in the list, returnes the stored item.
 *      Otherwise calls the O.S. to allocate memory.
 *  Parameters:
 *      pool_handle - must be a valid pool handle.
 *      free_list  - must be valid, non null, pointer to a linked list.
 *  Returns:
 *      Non NULL on success. NULL on failure.
 *****************************************************************************/
void *
THREADPOOL_INT_FreeListAlloc( THREADPOOL_API_POOLHANDLE pool_handle,
               FreeList * free_list )
{
    FreeListNode *ret = NULL;
    THREADPOOL_MGR_t *pool_p = ( THREADPOOL_MGR_t * ) pool_handle;

    assert( pool_p != NULL );
    assert( free_list != NULL );

    if( (pool_p == NULL) || (free_list == NULL) )
        return NULL;

    if( free_list->head ) {
        ret = free_list->head;
        free_list->head = free_list->head->next;
        free_list->freeListLength--;
    } else {
        ret = pool_p->mem_alloc( free_list->element_size );
    }

    return ret;
}

/****************************************************************************
 * Function: THREADPOOL_INT_FreeListFree
 *
 *  Description:
 *      Returns an item to the Free List.
 *      If the free list is smaller than the max size than
 *      adds the item to the free list.
 *      Otherwise returns the item to the O.S.
 *  Parameters:
 *      pool_handle - must be a valid pool handle.
 *      free_list  - must be valid, non null, pointer to a free list.
 *      element - must be a pointer allocated by THREADPOOL_INT_FreeListAlloc
 *  Returns:
 *      0 on success. Nonzero on failure.
 *      Always returns 0.
 *****************************************************************************/
int
THREADPOOL_INT_FreeListFree( THREADPOOL_API_POOLHANDLE pool_handle,
              FreeList * free_list,
              void *element )
{

    FreeListNode *temp = NULL;
    THREADPOOL_MGR_t *pool_p = ( THREADPOOL_MGR_t * ) pool_handle;

    assert (pool_p != NULL);
    assert( free_list != NULL );

    if( (pool_p == NULL) || (free_list == NULL) )
        return EINVAL;

    if( ( element != NULL ) &&
        ( ( free_list->freeListLength + 1 ) <
          free_list->maxFreeListLength ) ) {
        free_list->freeListLength++;
        temp = ( FreeListNode * ) element;
        temp->next = free_list->head;
        free_list->head = temp;

    } else {

        pool_p->mem_free( element );
    }

    return 0;
}

/****************************************************************************
 * Function: THREADPOOL_INT_FreeListDestroy
 *
 *  Description:
 *      Releases the resources stored with the free list.
 *  Parameters:
 *      pool_handle - must be a valid pool handle.
 *      free_list  - must be valid, non null, pointer to a linked list.
 *  Returns:
 *      0 on success. Nonzero on failure.
 *      Always returns 0.
 *****************************************************************************/
int
THREADPOOL_INT_FreeListDestroy( THREADPOOL_API_POOLHANDLE pool_handle,
                 FreeList * free_list )
{
    FreeListNode *temp = NULL;
    THREADPOOL_MGR_t *pool_p = ( THREADPOOL_MGR_t * ) pool_handle;
    int i = 0;

    assert (pool_p != NULL);
    assert( free_list != NULL );

    if( (pool_p == NULL) || (free_list == NULL) )
        return EINVAL;

    while( free_list->head ) {
        i++;
        temp = free_list->head->next;
        pool_p->mem_free( free_list->head );
        free_list->head = temp;
    }

    free_list->freeListLength = 0;

    return 0;
}

