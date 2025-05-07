/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DB Manager: Section Memory
*  File Name           :  smem.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  Section memory management. Task to free sections.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   CERQUEIA  $$Date:   Dec 17 2002 16:48:36  $
*
******************************************************************************/


/***************************************************************************
 m_free, m_malloc may operate on different memory pools (with different
   free list handlers) concurrently. However if two tasks call the routines
   sharing the same memory pool then OSEnterCritical and OSExitCritical
   must encapsulate the routines.
 ***************************************************************************/

/* ANSI includes */
#include <stdio.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intramodule includes */
#include "smem.h"
#include "coredbg.h"

/* Intermodule includes */
#include "mfrevent.h"
#include "coretask.h"

#define MEM_ADDPTR(p, offset) (MEM_HEADER *)((void **)(p) + (offset))


#define MEMORY_FREED                    (0)
#define KEY_OUTSIDE_OF_POOL             (1)
#define BUFFER_END_OUTSIDE_OF_POOL      (2)
#define BUFFER_END_VIOLATES_NEXT_BUFFER (3)
#define BUFFER_END_CORRUPT              (4)
#define BUFFER_NULL_POINTER             (5)
#define TASK_INCOMPLETE                 (6)

typedef union mfr_payload
{
  OS_PAYLOAD payload;
  MFR_PL_FREE_BUFFER pl_buffer;
} MFR_PAYLOAD;

OS_EVENT *MFR_EV_QUEUE;

static int MemoryFree(MFR_PL_FREE_BUFFER *pl_buffer);

#ifdef ENABLE_EVENT_PROFILING

static EVENT_INFO_NODE mf_events[MF_MAX_EVENT+1];
EVENT_PROFILING mf_event_profile = {
                                        "MemFree",
                                        MF_MAX_EVENT,
                                        0,
                                        mf_events
                                     };
#endif /* ENABLE_EVENT_PROFILING */


/*******************************************************************************
 *
 *  Function Name : MemFreeTask
 *  Description   : Task to free section memory buffers.
 *
 *  Parameters    : void *pdata
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void MemFreeTask(void *pdata)
{
    ULONG msg_event;
    MFR_PAYLOAD mfr_payload;
    USHORT payload_size;
    UBYTE err;

    OSSemPend(task_sync_sem, 0, &err);

    /*    Initialisation goes here. */

    OSSemPost(task_sync_sem);

    for(;;)
    {
        if(OSQPendPayload(MFR_EV_QUEUE,
                      &msg_event,
                      &mfr_payload.payload,
                      &payload_size,
                      0) == OS_NO_ERR)
        {


            /* Used for event profiling */
            EVENT_TRACE_SET_IN_TIME(mf_event_profile, msg_event);

            switch(msg_event)
            {
                case MFR_EV_FREE_BUFFER:
                  (void) MemoryFree(&mfr_payload.pl_buffer);
                  break;
                default:
                  break;
             }

            /* Used for event profiling */
            EVENT_TRACE_SET_OUT_TIME(mf_event_profile);


        }
    }
}

/*******************************************************************************
 *
 *  Function Name : MemoryFree
 *  Description   : Frees memory block allocated by MemoryAllocate.
 *                  pool_data points to a structure containing the pool details
 *                  togrether with the area to be freed.
 *
 *  Parameters    : MFR_PL_FREE_BUFFER *pl_buffer
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
/*CQ 882883 - separating the section memory pool from the existing section memory pool*/
static int MemoryFree(MFR_PL_FREE_BUFFER *pl_buffer)
{
    int         ret_status = TASK_INCOMPLETE;
    volatile MEM_HEADER  *mptr = (MEM_HEADER *) pl_buffer->buffer_tag;
    volatile MEMORY_POOL *pool_data = pl_buffer->pool;
    MEM_HEADER  *p;
    MEM_HEADER  *mptr_end = NULL;
    UBYTE       err;

    if(mptr < pool_data->pool_bottom || mptr >= pool_data->pool_top)
    {
        ret_status = KEY_OUTSIDE_OF_POOL;
    }
    else
    {
        /* CQ959963
            This will avoid conflict happens when a low priority task
            acquired global mutex of critical section and higher priority,
            here memfree task pending for that global mutex, that time
            section task allocates a node and setting quiescent to FALSE,
            then DBMAN task setting the same again to TRUE when it tries to
            free the memory on failure. this creates memfree task to free
            the memory even though free list is already changed */
        OSSemPend(pool_data->freelist_protection_sem, OS_NO_TIMEOUT, &err);

        while(ret_status == TASK_INCOMPLETE)
        {
            pool_data->quiescent = TRUE;

            /* Locate free list before and after block */
            p = (MEM_HEADER *)pool_data->pool_key;
            while (p != NULL)
            {
                if ((mptr > p && mptr < p->next_m_head) ||
                (p >= p->next_m_head && (mptr > p || mptr < p->next_m_head)))
                {
                    break;
                }
                p = p->next_m_head;
            }

            if (p == NULL)
            {
                ret_status = BUFFER_NULL_POINTER;
            }
            else
            {
                mptr_end = MEM_ADDPTR(mptr, mptr->size);

                if(mptr_end > pool_data->pool_top)
                {
                    ret_status = BUFFER_END_OUTSIDE_OF_POOL;
                }
                else
                {
                    if(mptr < p) /* p must point to the rightmost free block. */
                    {
                        if(mptr_end > p->next_m_head)
                        {
                            /* The section extends into the next free area. */
                            ret_status = BUFFER_END_VIOLATES_NEXT_BUFFER;
                        }
                    }
                    else if(mptr > p)
                    {
                        if((p < p->next_m_head) && (mptr_end > p->next_m_head))
                        {
                            /* The section extends into the next free area. */
                            ret_status = BUFFER_END_VIOLATES_NEXT_BUFFER;
                        }
                    }
                    else
                    {
                        /* mptr is equal to p; but this is impossible since p marks a free zone. */
                        ret_status = BUFFER_END_CORRUPT;
                    }
                }
            }

            if(pool_data->mem_pool_protection == MEMORY_POOL_PROTECTION_METHOD_USE_CRITICAL_SECTION)
            {
                OSEnterCritical();
            }

            if(pool_data->quiescent == TRUE)
            {
                if(ret_status == TASK_INCOMPLETE)
                {
                    ret_status = MEMORY_FREED;

                    /* Merge block with lower block if possible */
                    if(MEM_ADDPTR(p, p->size) == mptr)
                    {
                        p->size += mptr->size;
                        mptr = p;
                    }
                    else
                    {
                        mptr->next_m_head = p->next_m_head;
                        p->next_m_head = (MEM_HEADER *)mptr;
                    }

                    /* Merge block with upper block if possible */
                    if(mptr_end == mptr->next_m_head)
                    {
                        mptr->size += mptr->next_m_head->size;
                        mptr->next_m_head = mptr->next_m_head->next_m_head;
                    }

                    pool_data->pool_key = mptr;
                }
            }
            else
            {
                ret_status = TASK_INCOMPLETE;
            }

            /* CQ959963
                when memory free on failure happens from two tasks the lower
                priority task set TRUE can be falsly used by higher priority
                task. But this situation will not come now bcoz of the semaphore
                used on top. still it will be there for future proof when
                critical section will get removed */
            pool_data->quiescent = FALSE;
            if(pool_data->mem_pool_protection == MEMORY_POOL_PROTECTION_METHOD_USE_CRITICAL_SECTION)
            {
                OSExitCritical();
            }
        }

        OSSemPost(pool_data->freelist_protection_sem);
    }
    return(ret_status);
}

/*******************************************************************************
 *
 *  Function Name : MemoryInitialise
 *  Description   : Inititialises memory pool & sets up input structure
 *                  with initial configuration
 *
 *  Parameters    : MEMORY_POOL *new_pool, void **pool_base, USHORT pool_size
 *  Changes       : new_pool
 *  Returns       : none
 *
 ******************************************************************************/
void MemoryInitialise(MEMORY_POOL                   *new_pool,
                      void                          **pool_base,
                      ULONG                         pool_size,
                      MEMORY_POOL_PROTECTION_METHOD mem_pool_protection)
{
    MEM_HEADER *p;

    p = (MEM_HEADER *)pool_base;
    p->next_m_head = p;
    p->size = pool_size;

    new_pool->mem_pool_protection = mem_pool_protection;
    new_pool->pool_bottom = (MEM_HEADER *)pool_base;
    new_pool->pool_top = (MEM_HEADER *)(pool_base + pool_size);
    new_pool->pool_key = (MEM_HEADER *)pool_base;
    new_pool->quiescent = TRUE;
    new_pool->freelist_protection_sem = OSSemCreate(1);
}


/*******************************************************************************
 *
 *  Function Name : MemoryAllocate
 *  Description   : Allocates memory
 *
 *  Parameters    : MEMORY_POOL *pool_data, unsigned size
 *  Changes       : pool_data
 *  Returns       : Pointer to new buffer, or NULL if none free.
 *
 ******************************************************************************/
MEM_HEADER *MemoryAllocate(MEMORY_POOL *pool_data, unsigned size)
{
    MEM_HEADER *p;
    MEM_HEADER *pp;
    MEM_HEADER *bestpp;
    ULONG      nblocks;
    ULONG      bestsize;
    UBYTE      err;

    nblocks = ((ULONG)(size + sizeof(MEM_HEADER) + sizeof(void *) - 1) / sizeof(void *));
    
    /*CQ 882883 - separating the section memory pool from the existing section memory pool*/
    /* CQ959963
        When critical section used quiescent flag itself will take care of the
        protection between free and allocate. hence here semaphore is not required
        for critical section */
    if(pool_data->mem_pool_protection == MEMORY_POOL_PROTECTION_METHOD_USE_MUTUAL_EXCLUSION)
    {
        OSSemPend(pool_data->freelist_protection_sem, OS_NO_TIMEOUT, &err);
    }

    /* Find smallest area to fit block in */
    pp = (MEM_HEADER *)pool_data->pool_key;
    bestpp = NULL;
    bestsize = (ULONG)-1;
    do
    {
        p = pp->next_m_head;
        if(p->size >= nblocks && p->size < bestsize)
        {
            bestpp = pp;
            bestsize = p->size;
            if(p->size == nblocks) break;  /* Found exact fit */
        }
        pp = p;
    }
    while(pp != pool_data->pool_key);

    if(bestpp == NULL)
    {
        pp = NULL;
    }
    else
    {
        p = bestpp->next_m_head;

        if(p->size <= (nblocks + (sizeof(MEM_HEADER) - 1) / sizeof(void *)))
        {
            if(p == p->next_m_head)
            {
                pp = NULL;  /* Do not remove last free block */
            }
            else
            {
                nblocks = p->size;
                bestpp->next_m_head = p->next_m_head;
                pp = p;
            }
        }
        else
        {
            p->size -= nblocks;
            pp = MEM_ADDPTR(p, p->size);
        }

        if(pp != NULL)
        {
            pp->size = nblocks;
            pp->next_m_head = NULL;
            pool_data->pool_key = bestpp;
            pool_data->quiescent = FALSE;
        }
    }

    /*CQ 882883 - separating the section memory pool from the existing section memory pool*/
    if(pool_data->mem_pool_protection == MEMORY_POOL_PROTECTION_METHOD_USE_MUTUAL_EXCLUSION)
    {
        OSSemPost(pool_data->freelist_protection_sem);
    }

    return(pp);
}


/*******************************************************************************
 *
 *  Function Name : MemoryLeft
 *  Description   : Calculates approximate amount of total memory left
 *
 *  Parameters    : MEM_HEADER *pool_key: free list handler
 *  Changes       :
 *  Returns       : Number of bytes left
 *
 ******************************************************************************/
ULONG MemoryLeft(MEM_HEADER *pool_key)
{
    MEM_HEADER *p = pool_key;
    ULONG      left = 0;

    do
    {
        left += p->size;
        p = p->next_m_head;
    }
    while(p != pool_key);

    return(left * sizeof(void *));
}

/*******************************************************************************
 *
 *  Function Name : MemoryFreeOnFailure
 *  Description   : Frees memory on failure of event post.
 *
 *  Parameters    : MEMORY_POOL *pool, TAG buffer_tag
 *  Changes       : section memory
 *  Returns       : None
 *
 ******************************************************************************/
void MemoryFreeOnFailure(MEMORY_POOL *pool, TAG buffer_tag)
{
    MFR_PL_FREE_BUFFER pl_buffer;

    pl_buffer.pool = pool;
    pl_buffer.buffer_tag = buffer_tag;
    (void)MemoryFree(&pl_buffer);
}

