/*****************************************************************************
*  Copyright (c) 2007  : NDS ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : DirecTV Core 4.2
*  Task/Module Name    : HEAP Memory Manager Common
*  File Name           : dlcommon.c
*  Author              : Igor Kopriva
*  Originated          :
*
*  Description         :
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   koprivai  $$Date:   Nov 15 2007 18:20:14  $
*
******************************************************************************/

/* ANSI includes */
#include <stdlib.h>
#include <string.h>

/* General includes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"

/* NetFront Includes */
#include "nfengine.h"
#include "nfcfg.h"
#include "nfmem.h"

/* Intramodule includes*/
#include "nfdlheap.h"
#include "nfdlcommon.h"
#include "nfdlbucket.h"
#include "nfdlmalloc.h"
#include "nfdlheapstats.h"

#ifdef NF_DLM_HEAP_USED
/*******************************************************************************
 *
 *  Function Name : DlHeapMalloc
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

void *DlHeapClientMalloc(USHORT client_id, size_t size, DL_HEAP_CONTEXT * ctx)
{
    void *result = NULL;
    DL_HEAP_CONTEXT *ctx_fn = (DL_HEAP_CONTEXT *) ctx;

    if(ctx_fn != NULL)
    {
	/*locks*/
        if(ctx_fn->p_functions->p_lock != NULL)
        {
            /*attempt lock*/
            if(!ctx_fn->p_functions->p_lock())
            {
	         /*lock failed*/
                return(NULL);
            }
        }

        /*call interface function*/
        result = ctx_fn->p_functions->p_malloc(client_id, size, ctx);

        /*locks*/
        if(ctx_fn->p_functions->p_unlock != NULL)
        {
            /*attempt unlock*/
           ctx_fn->p_functions->p_unlock();
        }
    }

    return result;
}

/*******************************************************************************
 *
 *  Function Name : DlHeapFree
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
void DlHeapFree(void* ptr, DL_HEAP_CONTEXT * ctx)
{
    DL_HEAP_CONTEXT *ctx_fn = (DL_HEAP_CONTEXT *) ctx;

    if(ctx_fn != NULL)
    {
        /*locks*/
        if(ctx_fn->p_functions->p_lock != NULL)
        {
            /*attempt lock*/
            if(!ctx_fn->p_functions->p_lock())
            {
                /*lock failed*/
                return;
            }
        }

        ctx_fn->p_functions->p_free(ptr, ctx);

        /*locks*/
        if(ctx_fn->p_functions->p_unlock != NULL)
        {
            /*attempt unlock*/
           ctx_fn->p_functions->p_unlock();
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : DlHeapMemsize
 *
 *  Description   : Function to determine the size of a chunk of memory previously
 *                : allocated with DlHeapClientMalloc().
 *
 *  Parameters    : ptr - Pointer to start of memory block allocated by APIMalloc()
 *
 *  Changes       : Nothing
 *
 *  Returns       : Size in bytes of memory pointer to by 'ptr'. If fails 0xffffff is returned
 *
 ******************************************************************************/
size_t DlHeapMemsize(void* ptr, DL_HEAP_CONTEXT * ctx)
{
    DL_HEAP_CONTEXT *ctx_fn = (DL_HEAP_CONTEXT *) ctx;
    size_t result = 0u;

    if(ctx_fn != NULL)
    {
        /*locks*/
        if(ctx_fn->p_functions->p_lock != NULL)
        {
            /*attempt lock*/
            if(!ctx_fn->p_functions->p_lock())
            {
                /*lock failed*/
                return ~((size_t)0);
            }
        }

        result = ctx_fn->p_functions->p_memsize(ptr, ctx);

        /*locks*/
        if(ctx_fn->p_functions->p_unlock != NULL)
        {
            /*attempt unlock*/
           ctx_fn->p_functions->p_unlock();
        }
    }

    return result;
}

/*******************************************************************************
 *
 *  Function Name : DlHeapClientRealloc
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
void *DlHeapClientRealloc(USHORT client_id, void *ptr, size_t newsize, DL_HEAP_CONTEXT * ctx)
{
    void *result = NULL;
    DL_HEAP_CONTEXT *ctx_fn = (DL_HEAP_CONTEXT *) ctx;

    if(ctx_fn != NULL)
    {
        /*locks*/
        if(ctx_fn->p_functions->p_lock != NULL)
        {
            /*attempt lock*/
            if(!ctx_fn->p_functions->p_lock())
            {
                /*lock failed*/
                return(NULL);
            }
        }

        result = ctx_fn->p_functions->p_realloc(client_id, ptr, newsize, ctx);

        /*locks*/
        if(ctx_fn->p_functions->p_unlock != NULL)
        {
            /*attempt unlock*/
           ctx_fn->p_functions->p_unlock();
        }
    }

    return result;
}

/******************************************************************************
 *
 *  Function Name : DlHeapClientCalloc
 *
 *  Description   : Function to allocate a chunk of memory at a given size and
 *                  zero the chunk.
 *
 *  Parameters    : size - Size in bytes of desired memory block
 *                  client_id - ID of client allocating memory
 *
 *  Returns       : Pointer to memory block allocated
 *
 *****************************************************************************/
void *DlHeapClientCalloc(USHORT client_id, size_t size, DL_HEAP_CONTEXT * ctx)
{
    void *mem = DlHeapClientMalloc(client_id, size, ctx);

    if (mem)
    {
        memset(mem, 0, size);
    }

    return mem;
}



/*******************************************************************************
 *
 *  Function Name : DlHeapConfigureMemory
 *
 *  Description   : Configures memory and
 *
 *  Parameters    : void
 *
 *  Returns       :
 *
 ******************************************************************************/
void DlHeapConfigureMemory(void * heap_ptr, size_t heap_size, DL_HEAP_CONTEXT *ctx)
{
    size_t real_size;

    ctx->memory_base = ALIGN_PTR(heap_ptr, MALLOC_ALIGNMENT);

    real_size = (size_t)(((ULONG)heap_ptr + heap_size) - (ULONG)ctx->memory_base);

#ifdef HEAP_EXTRA_SANITY
    ctx->memory_end = (UBYTE *)heap_ptr + heap_size;
#endif


    ctx->mspace_ctx =
        create_mspace_with_base(heap_ptr,
                                real_size,
                                0);
}

size_t DlHeapDestroy(DL_HEAP_CONTEXT *ctx)
{
    return (destroy_mspace(ctx->mspace_ctx));
}


#endif /* NF_DLM_HEAP_USED */
