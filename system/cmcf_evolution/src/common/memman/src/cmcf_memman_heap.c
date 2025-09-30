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
*  File Name           : cmcf_memman_heap.c
*  Author              : Aravind HT
*  Originated          : Borrowed from Core Heap Implementation.
*
*  Description         : A simple "flat" heap implementation.
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.10  $$Author:   vimaladhithank  $$Date:   Apr 20 2007 13:46:22  $
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e553 */
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include "stdbool.h"

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"

/* Intermodule includes */
#include "system_common.h"

#ifdef ENABLE_MEMORY_CHECKER
/* Library headers */
#include "mem_check.h"
#endif

#include "memman_common.h"
#include "memman_api.h"
#include "mem_defs.h"
#include "memman.h"
#include "systemutil_thread.h"
#include "cmcf_heap.h"
#include "cmcf_memman_internal.h"
#include "diag_log.h"

#ifdef ENABLE_RAM_ANALYSIS
#define ENABLE_MEMMAN_POOL_STATS
#ifdef MEM_LOGS_TO_FILE
#define MEMORY_ANALYSIS_LOG_FILE_NAME "/mnt/flash/memoryanalysis.log"
#define MEM_ANALYSIS_LOG_TO_FILE(msg, ...)   do {\
                                                FILE *fp = NULL; \
                                                fp = fopen(MEMORY_ANALYSIS_LOG_FILE_NAME, "ab"); \
                                                if(fp!=NULL){ \
                                                    fprintf( \
                                                        fp, \
                                                       msg "\n",\
                                                       ##__VA_ARGS__);\
                                                    fclose(fp);\
                                                } \
                                            } while (0);

#define MEM_ANALYSIS_LOG(param) MEM_ANALYSIS_LOG_TO_FILE param
#else
#define MEM_ANALYSIS_LOG(param) printf param; printf("\n");fflush(stdout);
#endif
#endif

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e553 */

#define CMCF_MEMORY_POOL_NAME "CMCF_POOL"

/*CQ 1280947 - Global mutex for acessing MEMMAN data structures */
extern SYSTEMUTIL_THR_Mutex_t memman_mutex;

/* Component id for debug logs */
uint8_t f_memman_logging_id;

/* Keeps count on no. of initialisations that were done */
static uint8_t f_memman_user_cnt = 0U;

static MEMPOOL_NODE  MemManArray[MEMMAN_API_NB_POOL_MAX];
static MEMPOOL_NODE* pool_list_head = (MEMPOOL_NODE *) NULL;
static MEMPOOL_NODE* pool_list_end = (MEMPOOL_NODE *) NULL;
static uint8_t       f_poolRegCount = 0U;
static uint8_t       cmcf_memory_pool[CMCF_MEMORY_POOL_SIZE];
static MEMMAN_API_MemoryPoolHandle *cmcf_memory_pool_hdl = NULL;
static bool   memman_diag_initialized = false ;

static SYSTEM_STATUS MEMMAN_InitDiag(void);

static void PoolNameReformat(char *dst, const char *src);

static MEMMAN_API_MemoryPoolHandle *PoolRegistryLookup(char *name);

static SYSTEM_STATUS PoolRegister(MEMMAN_API_MemoryPoolHandle *handle,
                                  MEMMAN_API_MemoryPoolHandle **pool_handle);

static void PoolDeregister(MEMMAN_API_MemoryPoolHandle *handle);

static void MemNodePush(FREE_LIST *self, void *linkable);

static void *MemNodePop(FREE_LIST *self);

static void InitMemoryNodes(void);

static SYSTEM_STATUS MEMMAN_INT_MemoryPoolCreateFixedSizeP(
                            MEMMAN_API_MemoryPoolHandle **pool,
                            char *name,
                            void *baseAddr,
                            uint32_t maxSize);

static AllocatorFrame *AllocatorNewFrame(MEMMAN_API_MemoryPoolHandle *pool,
                                         uint32_t elemSize,
                                         uint32_t elemNumber);

static int32_t FrameElemIsFree(AllocatorFrame *frame,
                               uint32_t theIndex,
                               uint32_t theSize,
                               uint32_t theNumber);

static MEMMAN_API_Allocator *MHWMemCreateAllocator(MEMMAN_API_MemoryPoolHandle *pool,
                                                   uint32_t elemSize,
                                                   uint32_t elemNumber,
                                                   uint32_t numberIncrement);

static void   *MHWMemAllocElement(MEMMAN_API_MemoryPoolHandle *pool,
                                  MEMMAN_API_Allocator *theAllocator);

static SYSTEM_STATUS MHWMemDestroyAllocator(MEMMAN_API_MemoryPoolHandle *pool,
                                            MEMMAN_API_Allocator *theAllocator);

static SYSTEM_STATUS MHWMemFreeElement(MEMMAN_API_MemoryPoolHandle *pool,
                                       MEMMAN_API_Allocator *theAllocator,
                                       void *theElement);



#ifdef ENABLE_MEMORY_CHECKER

void MEMMAN_MemLeak_MonitorON(void);
void MEMMAN_MemLeak_MonitorOFF(void);

#ifdef ENABLE_MEMORY_CHECKER_STACK_TRACE
extern void __cyg_profile_dump_trace(int level, void * ptr);
#endif
#endif

/******************************************************************************/

/* free memory nodes list */
FREE_LIST free_mem_nodes =
{
    MemNodePush,
    MemNodePop,
    NULL,
    0
};

/*===========================================================================*/
/**
 * \brief MEMMAN_InitDiag
 *
 * \param[in] void.
 *
 * \return #DIAG_LOG_STATUS_SUCCESS - Diag registered successfully.
 * \return #DIAG_LOG_STATUS_FAILURE - Failed to register.
 *
 */
/*===========================================================================*/
static SYSTEM_STATUS MEMMAN_InitDiag(void)
{
    SYSTEM_STATUS status = DIAG_LOG_STATUS_SUCCESS;
    /* flag to check diag initialization status */
    uint32_t      memman_logging_id = MEMMAN_COMP_ID;

    DIAG_DECLARE_FUNCTION("MEMMAN_InitDiag");
    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    if(!memman_diag_initialized)
    {
        if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_Init())
        {
            DIAG_LOG_ERROR(f_memman_logging_id, ("DIAG_LOG_Init Failed"));
        }
        else if(DIAG_LOG_STATUS_SUCCESS != (status = DIAG_LOG_RegisterTraceSegment(
                                                (const char*)"CMCF_MemMan",
                                                0,
                                                NULL,
                                                &memman_logging_id)))
        {
            DIAG_LOG_ERROR(f_memman_logging_id, ("DIAG_LOG_RegisterTraceSegment Failed"));
        }
        else
        {
            f_memman_logging_id = (uint8_t)memman_logging_id;
            memman_diag_initialized = true;
        }
    }

    return(status);
}

/******************************************************************************
 *  Function Name : MEMMAN_TermDiag
 *****************************************************************************/
 /*!
 *  \brief         This function terminates Diag
 *
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  MEMMAN_API_STATUS_OK if completed successfully.
 *                  MEMMAN_API_STATUS_FAILURE The function has failed.
 *
 *  \pre           System Alarm should be intialized
 *
 *  \post          It just terminates DIAG
 *****************************************************************************/
SYSTEM_STATUS MEMMAN_TermDiag(void)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("MEMMAN_TermDiag");
    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    if(memman_diag_initialized)
    {
        if(DIAG_LOG_STATUS_SUCCESS != (status = DIAG_LOG_UnregisterTraceSegment(f_memman_logging_id)))
        {
            DIAG_LOG_ERROR(f_memman_logging_id, ("DIAG_LOG_UnregisterTraceSegment Failed 0x%X", status));
        }
        else if(DIAG_LOG_STATUS_SUCCESS != (status = DIAG_LOG_Term()))
        {
            DIAG_LOG_ERROR(f_memman_logging_id, ("DIAG_LOG_Term Failed 0x%X", status));
        }
        else
        {
            status = MEMMAN_API_STATUS_OK;
            memman_diag_initialized = false;
        }
    }

    DIAG_LOG_FN_EXIT(f_memman_logging_id, status);
    return (status);
}

/*===========================================================================*/
/**
 * \brief PoolNameReformat
 *        Spaces within pool name are substituted with underscores ('_').
 *
 * \param[in] dst output string.
 * \param[in] src input string.
 *
 * \return void
 *
 */
/*===========================================================================*/
static void PoolNameReformat(char *dst, const char *src)
{
    uint32_t pos = 0U;

    strncpy(dst, src, (MEMMAN_API_MAX_POOL_NAME_LEN-1U));
    dst[MEMMAN_API_MAX_POOL_NAME_LEN-1U] = '\0';

    for (pos = 0U; pos < (MEMMAN_API_MAX_POOL_NAME_LEN-1U); pos++)
    {
        if (dst[pos] == ' ')
        {
            dst[pos] = '_';
        }
    }
}

/*===========================================================================*/
/**
 * \brief PoolRegistryLookup
 *        check if a pool already exists with the same name.
 *
 * \param[in] name name of the pool.
 *
 * \return handle to the pool if already exists
 *         NULL if not found
 *
 */
/*===========================================================================*/
static MEMMAN_API_MemoryPoolHandle *PoolRegistryLookup(char *name)
{
    MEMPOOL_NODE*                handle = pool_list_head;
    MEMMAN_API_MemoryPoolHandle* ret_handle = NULL;

    /*
     * search until name found or end of the list reached
     */
    while((handle != NULL) &&
        (strcmp((const char*)name, (const char*)handle->poolHandle.name) != 0))
    {
        handle = handle->next;
    }
    /*
     * pool already exists
     */
    if(handle != NULL)
    {
        ret_handle = &(handle->poolHandle);
    }
    /*
     * returns pointer to the found pool or NULL if not exists in the list
     */
    return(ret_handle);
}

/*===========================================================================*/
/**
 * \brief PoolRegister
 *        add memory pool details to the list.
 *
 * \param[in] handle handle containing pool details.
 * \param[in] pool_handle to be filled for the client.
 */
/*===========================================================================*/
static SYSTEM_STATUS PoolRegister(MEMMAN_API_MemoryPoolHandle *handle,
                                  MEMMAN_API_MemoryPoolHandle **pool_handle)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;
    MEMPOOL_NODE* node_ptr = NULL;
    bool          loop_ctrl_flag = false; /* Do Not Alter the value */

    DIAG_DECLARE_FUNCTION("PoolRegister");
    do
    {
        DIAG_LOG_FN_ENTRY(f_memman_logging_id);

        *pool_handle = NULL;

        if(handle == NULL)
        {
            DIAG_LOG_ERROR(f_memman_logging_id, ("Invalid handle"));
            break;
        }

        node_ptr = (MEMPOOL_NODE *)MemNodePop(&free_mem_nodes);
        if(node_ptr!= NULL)   /* Memory allocation success */
        {
            /*
             * save pool details
             */
            node_ptr->poolHandle = *handle;
            node_ptr->next = NULL;
            /*
             * adding first item
             */
            if((pool_list_head == NULL) && (pool_list_end == NULL))
            {
                pool_list_head = node_ptr;
                pool_list_end = node_ptr;
            }
            else    /* add at the end */
            {
                pool_list_end->next = node_ptr;
                pool_list_end = node_ptr;
            }
            f_poolRegCount++;
            *pool_handle = &(node_ptr->poolHandle);
            status = MEMMAN_API_STATUS_OK;
        }

    }while(loop_ctrl_flag);

    DIAG_LOG_FN_EXIT(f_memman_logging_id, status);
    return(status);
}

/*===========================================================================*/
/**
 * \brief PoolDeregister
 *         deletes the specified node from the list
 *
 * \param[in] handle - pointer to the Node containing handle to be deleted.
 *
 * \return Nothing
 *
 */
/*===========================================================================*/
static void PoolDeregister(MEMMAN_API_MemoryPoolHandle *handle)
{
    MEMPOOL_NODE* ptr = NULL;    /* points to the node to be deleted */
    MEMPOOL_NODE* prev = NULL;   /* points to the previous node */
    MEMPOOL_NODE* node_to_be_deleted = NULL;   /* points to the next node to head node */

    DIAG_DECLARE_FUNCTION("PoolDeregister");
    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    if(handle != NULL)
    {
        prev = pool_list_head;
        ptr = pool_list_head;

        /* CQ 1280947 check whether handle is of head node or head and end node (SIZE == 1) */
        if((&(pool_list_head->poolHandle) == handle))
        {
                /* pool is a head node */
            node_to_be_deleted = pool_list_head;
            pool_list_head = pool_list_head->next;

                /* pool is a end node: (SIZE == 1)*/
            if(&(pool_list_end->poolHandle) == handle)
            {
                pool_list_end = pool_list_end->next;
            }

            /* CQ 1280947 : push node to the free nodes list */
            MemNodePush(&free_mem_nodes, node_to_be_deleted);
            f_poolRegCount--;
        }
        else
        {
            while( ptr != NULL )
            {
                if(&(ptr->poolHandle) == handle)
                {
                    prev->next = ptr->next;
                    MemNodePush(&free_mem_nodes, ptr);
                    f_poolRegCount--;
                    break;
                }
                else
                {
                    prev = ptr;
                    ptr = ptr->next;
                }
            }
            if( &(pool_list_end->poolHandle) == handle )
            {
                pool_list_end = prev;
            }
        }
    }
    DIAG_LOG_FN_EXIT(f_memman_logging_id, MEMMAN_API_STATUS_OK);
}

/*===========================================================================*/
/**
 *  \brief MemNodePush
 *         Pushes current object onto a free list.
 *
 *  \param[in] Free list object and current object pointers.
 *
 *  \retval    Nothing.
 */
/*===========================================================================*/
static void MemNodePush(FREE_LIST *self, void *linkable)
{
    ((LINKABLE *)linkable)->next = self->top;
    self->top = linkable;
    self->item_count += 1;
    return;
}

/*===========================================================================*/
/**
 *  \brief MemNodePop
 *         Pops top object from a free list
 *
 *  \param[in] Free list object pointer.
 *
 *  \retval    Pointer to popped object.
 */
/*===========================================================================*/
static void *MemNodePop(FREE_LIST *self)
{
    LINKABLE *linkable = NULL;

    DIAG_DECLARE_FUNCTION("MemNodePop");

    if ( self->item_count == 0 )
    {
        DIAG_LOG_INFO(f_memman_logging_id, ("No more memory"));
    }
    else
    {
        linkable = self->top;
        self->top = linkable->next;
        linkable->next = NULL;
        self->item_count -= 1;
    }
    return (linkable);
}

/*===========================================================================*/
/**
 *  \brief  InitFreeMemoryNodes
 *          Initialises the memory node list
 *
 *  \param[in]  None.
 *  \retval     Nothing.
 */
/*===========================================================================*/
static void InitMemoryNodes(void)
{
    uint8_t cnt = 0U;

    for (cnt = 0; cnt < MEMMAN_API_NB_POOL_MAX; cnt++)
    {
        MemNodePush(&free_mem_nodes, &MemManArray[cnt]);
    }
    return;
}

/*===========================================================================*/
/**
 *  \brief  FreeFreeMemoryNodes
 *          Frees the memory node list
 *
 *  \param[in]  None.
 *  \retval     Nothing.
 */
/*===========================================================================*/
static void FreeMemoryNodes(void)
{
    while(free_mem_nodes.item_count)
    {
        MemNodePop(&free_mem_nodes);
    }
    return;
}

/*===========================================================================*/
/**
 *  \brief  MapHeapStatusToMemman
 *          Maps the Heap status codes to MEMMAN API status
 *
 *  \param[in]  heap_status - Heap status
 *  \retval     SYSTEM_STATUS - MEMMAN API status.
 */
/*===========================================================================*/
static SYSTEM_STATUS MapHeapStatusToMemman(HEAP_STATUS heap_status)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;

    switch(heap_status)
    {
        case HEAP_STATUS_OK:
            status = MEMMAN_API_STATUS_OK;
            break;
        case HEAP_STATUS_NO_MORE_MEMORY:
            status = MEMMAN_API_STATUS_NO_MORE_MEMORY;
            break;
        case HEAP_STATUS_INVALID_PARAM:
            status = MEMMAN_API_STATUS_INVALID_PARAMETER;
            break;
        default:
            break;
    }
    return status;
}

/*===========================================================================*/
/**
 * \brief Allocates memory of (elemSize*elemNumber) in a given memory pool and
 *        stores the allocated memory in the frame data.
 *
 * \return returns poniter to the AllocatorFrame
 *
 */
/*===========================================================================*/
static AllocatorFrame *AllocatorNewFrame(MEMMAN_API_MemoryPoolHandle *pool,
                                         uint32_t elemSize,
                                         uint32_t elemNumber)
{
    AllocatorFrame *frame = (AllocatorFrame *) NULL;
    uint32_t indexElem    = 0U;
    uint32_t total_size   = 0U;

    DIAG_DECLARE_FUNCTION("AllocatorNewFrame");
    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    total_size = MHW_OFFSET_OF(data, AllocatorFrame)+(elemNumber * elemSize);
    frame = (AllocatorFrame *) HEAP_Alloc(pool->mem_pool_handle,total_size);
    if(frame == NULL)
    {
        DIAG_LOG_ERROR(f_memman_logging_id,("Could not create frame"));
        return (AllocatorFrame *) NULL;
    }

    frame->next = (AllocatorFrame *) NULL;
    frame->firstFreeIndex = 0U;
    frame->allocatedCount = 0U;

    /* Put idx of the following in each entry */
    for (indexElem = 0U; indexElem < elemNumber; indexElem++)
    {
        *(uint32_t *) & frame->data[indexElem * elemSize] = indexElem + 1U;
    }
    DIAG_LOG_FN_EXIT("AllocatorNewFrame", MEMMAN_API_STATUS_OK);
    return frame;
}

/*===========================================================================*/
/**
 * \brief Create an allocator to store the elements data and requests to allocate
 *        frame structure
 *
 * \return returns poniter to the MEMMAN_API_Allocator
 *
 */
/*===========================================================================*/
static MEMMAN_API_Allocator *MHWMemCreateAllocator(MEMMAN_API_MemoryPoolHandle *pool, uint32_t elemSize,
                                                   uint32_t elemNumber, uint32_t numberIncrement)
{
    MEMMAN_API_Allocator *allocator = (MEMMAN_API_Allocator *) NULL;
    AllocatorFrame       *frame     = (AllocatorFrame *) NULL;

    DIAG_DECLARE_FUNCTION("MHWMemCreateAllocator");
    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    /*size and number should not be zero - return NULL if any one is 0*/
    if (elemSize == 0U || elemNumber == 0U)
    {
        DIAG_LOG_ERROR(f_memman_logging_id,("elemSize = %d , elemNumber = %d",elemSize,elemNumber));
        return (MEMMAN_API_Allocator *) NULL;
    }

    /*Allocate memory for MEMMAN_API_Allocator*/
    allocator = (MEMMAN_API_Allocator *) HEAP_Alloc(pool->mem_pool_handle, sizeof(MEMMAN_API_Allocator));
    if(allocator == NULL)
    {
        DIAG_LOG_ERROR(f_memman_logging_id,("Could not create allocator"));
        return (MEMMAN_API_Allocator *) NULL;
    }

    /*Create a New Frame with size (elemSize*elemNumber) and store it in frame data */
    frame = AllocatorNewFrame(pool, elemSize, elemNumber);
    if(frame == NULL)
    {
        (void) HEAP_Free(pool->mem_pool_handle, allocator);
        DIAG_LOG_ERROR(f_memman_logging_id,("Could not create frame"));
        return (MEMMAN_API_Allocator *) NULL;
    }

    allocator->firstFrame       = frame;
    allocator->firstFreeFrame   = frame;

    allocator->elemSize         = elemSize;
    allocator->elemNumber       = elemNumber;
    allocator->numberIncrement  = numberIncrement;

    DIAG_LOG_FN_EXIT("MHWMemCreateAllocator", MEMMAN_API_STATUS_OK);
    return allocator;
}

/*===========================================================================*/
/**
 * \brief Destroy the allocator in a given memory pool.
 *
 * \return returns MEMMAN_API_STATUS_OK on success,MEMMAN_API_STATUS_FAILURE on failure
 *
 */
/*===========================================================================*/
static SYSTEM_STATUS MHWMemDestroyAllocator(MEMMAN_API_MemoryPoolHandle *pool,
                                            MEMMAN_API_Allocator *theAllocator)
{
    SYSTEM_STATUS   status      = MEMMAN_API_STATUS_OK;
    AllocatorFrame *curFrame    = (AllocatorFrame *) NULL;
    AllocatorFrame *nextFrame   = (AllocatorFrame *) NULL;

    DIAG_DECLARE_FUNCTION("MHWMemDestroyAllocator");
    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    if (theAllocator == NULL)
    {
        DIAG_LOG_ERROR(f_memman_logging_id,("Attempt to destroy a non-existent allocator"));
        return MEMMAN_API_STATUS_NULL_POINTER;
    }

    curFrame = theAllocator->firstFrame;

    while(curFrame != (AllocatorFrame *) NULL)
    {
        nextFrame = curFrame->next;

        status = HEAP_Free(pool->mem_pool_handle, (void *)curFrame);
        status = MapHeapStatusToMemman(status);
        if (status != MEMMAN_API_STATUS_OK)
        {
            DIAG_LOG_ERROR(f_memman_logging_id,("Could not free allocator frame"));
            return MEMMAN_API_STATUS_FAILURE;
        }
        curFrame = nextFrame;
    }

    theAllocator->firstFrame      = (AllocatorFrame *) NULL;
    theAllocator->firstFreeFrame  = (AllocatorFrame *) NULL;

    theAllocator->elemSize        = 0U;
    theAllocator->elemNumber      = 0U;
    theAllocator->numberIncrement = 0U;

    status = HEAP_Free(pool->mem_pool_handle, (void *) theAllocator);
    status = MapHeapStatusToMemman(status);
    if (status != MEMMAN_API_STATUS_OK)
    {
        DIAG_LOG_ERROR(f_memman_logging_id,("Could not free allocator"));
        return MEMMAN_API_STATUS_FAILURE;
    }

    DIAG_LOG_FN_EXIT("MHWMemDestroyAllocator", status);
    return status;
}

/*===========================================================================*/
/**
 * \brief Allocate an element from a fixed-size element allocator.
 *        The size of the allocated element is the size given at allocator creation.
 *        If the allocator has no more free elements, then it is extended 
 *        (for more details, refer to MEMMAN_API_CreateAllocator())
 *
 * \return returns poniter to the allocated frame
 *
 */
/*===========================================================================*/
static void *MHWMemAllocElement(MEMMAN_API_MemoryPoolHandle *pool, MEMMAN_API_Allocator *theAllocator)
{
    AllocatorFrame *frame           = theAllocator->firstFreeFrame;
    AllocatorFrame *lastFrame       = (AllocatorFrame *) NULL;
    uint32_t        number          = theAllocator->elemNumber;
    uint32_t        numberIncrement = theAllocator->numberIncrement;
    uint8_t        *pointer         = (uint8_t *) NULL;

    DIAG_DECLARE_FUNCTION(("MHWMemAllocElement"));
    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    /* A frame is known to have free elements */
    if (frame != (AllocatorFrame *) NULL)
    {
        if (frame != theAllocator->firstFrame)
        {
            number = numberIncrement;
        }
    }
    else /* No frame is known to have free elements */
    {
        /* So we scan all the frames */
        frame = theAllocator->firstFrame;

        while ((frame != NULL) && (frame->allocatedCount >= number))
        {
            lastFrame = frame;
            frame     = frame->next;
            number    = numberIncrement;
        }

        /* No frame has free elements */
        if(frame == NULL)
        {
            /*create a new frame*/
            if ((theAllocator->firstFrame!= NULL) && (theAllocator->numberIncrement== 0U))
            {
                /* single-frame allocator, not growable */
                DIAG_LOG_WARN(f_memman_logging_id,("single-frame allocator is full in pool_name=%s",pool->name));
                return (void *) NULL;
            }
            else
            {
                frame = AllocatorNewFrame(pool, theAllocator->elemSize, number);
                if (frame == NULL)
                {
                    DIAG_LOG_ERROR(f_memman_logging_id,("unable to create new frame"));
                    return (void *) NULL;
                }
                /*and add it at the end of the frame list */
                lastFrame->next = frame;
            }
        }

        /* The current selected frame has at least one free block */
        theAllocator->firstFreeFrame = frame;
    }

    /* "Alloc" the first free element of this frame */
    pointer = &frame->data[frame->firstFreeIndex * theAllocator->elemSize];

    frame->firstFreeIndex = *(uint32_t *) pointer;
    frame->allocatedCount++;

    if (frame->allocatedCount >= number)
    {
        theAllocator->firstFreeFrame = (AllocatorFrame *) NULL;
    }

    DIAG_LOG_FN_EXIT("MHWMemAllocElement", MEMMAN_API_STATUS_OK);
    return (void *) pointer;
}

/*===========================================================================*/
/**
 * \brief Free an element from a given allocator.
 *        If the element is the only non-free element of its frame,
 *        and the frame is not the first empty frame, then the frame is also
 *        freed and the size of the allocator is reduced.
 *
 * \return returns MEMMAN_API_STATUS_OK on success
 *         returns MEMMAN_API_STATUS_NOT_ALLOCATOR_ELEM if not an element of the allocator
 *         returns MEMMAN_API_STATUS_BAD_ALIGNMENT if alignment is not correct
 *         returns MEMMAN_API_STATUS_ALREADY_FREE if element is already freed.
 *
 */
/*===========================================================================*/
static SYSTEM_STATUS MHWMemFreeElement(MEMMAN_API_MemoryPoolHandle *pool,
                                       MEMMAN_API_Allocator *theAllocator,
                                       void *theElement)
{
    SYSTEM_STATUS   status          = MEMMAN_API_STATUS_OK;
    AllocatorFrame *frame           = theAllocator->firstFrame;
    AllocatorFrame *prevFrame       = (AllocatorFrame *) NULL;
    uint32_t        elemSize        = theAllocator->elemSize;
    uint32_t        number          = theAllocator->elemNumber;
    uint32_t        numberIncrement = theAllocator->numberIncrement;;
    uint32_t        idx             = 0U;

    DIAG_DECLARE_FUNCTION(("MHWMemFreeElement"));
    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    /* Find the frame containing the element */
    while (frame != NULL &&
           ((theElement < (void *) &frame->data[0]) ||
            (theElement > (void *) &frame->data[elemSize * number])))
    {
        frame  = frame->next;
        number = numberIncrement;
    }

    /* No frame contains the element ! */
    if (frame == NULL)
    {
        DIAG_LOG_ERROR(f_memman_logging_id,("not an element of this allocator"));
        return MEMMAN_API_STATUS_NOT_ALLOCATOR_ELEM;
    }

    idx = (uint32_t) ((usWord_t) theElement - (usWord_t)&frame->data[0]) / elemSize;

    /* The element alignment is not good */
    if (/*lint -e(960)*/(usWord_t) (((usWord_t) theElement) - ((usWord_t) &frame->data[0])) != (uint32_t) (idx * elemSize))
    {
        DIAG_LOG_ERROR(f_memman_logging_id,("bad alignment for this element"));
        return MEMMAN_API_STATUS_BAD_ALIGNMENT;
    }

    if(FrameElemIsFree(frame, idx, elemSize, number))
    {
        DIAG_LOG_INFO(f_memman_logging_id,("this element is already free"));
        return MEMMAN_API_STATUS_ALREADY_FREE;
    }

    frame->allocatedCount--;
    *(uint32_t *) theElement = frame->firstFreeIndex;

    frame->firstFreeIndex = ( ((usWord_t )theElement - (usWord_t) &frame->data[0]) / elemSize );

    if ((frame != theAllocator->firstFrame) && (frame->allocatedCount == 0U))
    {
        /* The frame is empty, it's not the first : kill it ? */
        AllocatorFrame *anotherFrame = theAllocator->firstFrame;

        int32_t killIt = MEMMAN_API_FALSE;

        while ((anotherFrame != (AllocatorFrame *) NULL))
        {
            if (anotherFrame->next == frame)
            {
                prevFrame = anotherFrame;
            }
            /* There is another empty frame so kill the current one */
            if ((anotherFrame->allocatedCount == 0U) && (anotherFrame != frame))
            {
                killIt = MEMMAN_API_TRUE;
            }
            anotherFrame = anotherFrame->next;
        }

        if (!killIt)
        {
            prevFrame = (AllocatorFrame *) NULL;
        }
    }

    if (prevFrame != NULL)
    {
        prevFrame->next = frame->next;

        status = HEAP_Free(pool->mem_pool_handle, (void *)frame);
        status = MapHeapStatusToMemman(status);
        if (status != MEMMAN_API_STATUS_OK)
        {
            DIAG_LOG_ERROR(f_memman_logging_id,("Could not free frame"));
        }

        if (theAllocator->firstFreeFrame == (AllocatorFrame *) frame)
        {
            theAllocator->firstFreeFrame = (AllocatorFrame *) NULL;
        }
    }
    else if (theAllocator->firstFreeFrame == (AllocatorFrame *) NULL)
    {
        theAllocator->firstFreeFrame = frame;
    }
    else
    {
        /* MISRA happy */
    }

    DIAG_LOG_FN_EXIT("MHWMemFreeElement", status);
    return status;
}

/*===========================================================================*/
/**
 * \brief verifies element is freed or not
 *
 * \return returns MEMMAN_API_TRUE if element is freed
 *         returns MEMMAN_API_FALSE if not
 *
 */
/*===========================================================================*/
static int32_t FrameElemIsFree(AllocatorFrame *frame, uint32_t theIndex,
                               uint32_t theSize,uint32_t theNumber)
{
    uint32_t idx;
    int32_t count = theNumber;

    DIAG_DECLARE_FUNCTION(("FrameElemIsFree"));
    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    for (idx = frame->firstFreeIndex;
         (idx < theNumber) && (count-- > 0); idx = *(uint32_t *) & frame->data[idx * theSize])
    {
        if (idx == theIndex)
        {
            return MEMMAN_API_TRUE;
        }
    }

    if (idx < theNumber)
    {
        DIAG_LOG_ERROR(f_memman_logging_id,("Too many free elements in allocator"));
    }

    frame = frame;            /* MISRA happy */

    DIAG_LOG_FN_EXIT("FrameElemIsFree", MEMMAN_API_STATUS_OK);
    return MEMMAN_API_FALSE;
}
/*===========================================================================*/
/**
 * \brief Initialises the component client's library
 *
 * \return returns MEMMAN_API_STATUS_OK or MEMMAN_API_STATUS_FAILURE
 *
 * Initializes the component's client library
 */
/*===========================================================================*/
SYSTEM_STATUS MEMMAN_API_Init(void)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;
    DIAG_DECLARE_FUNCTION("MEMMAN_API_Init");


    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&memman_mutex))
    {
        DIAG_LOG_ERROR(f_memman_logging_id,("SYSTEMUTIL_THR_MutexLock failed !!!\n"));
    }
    else
    {
        if(f_memman_user_cnt == 0U)
        {
            (void)MEMMAN_InitDiag();
            InitMemoryNodes();

            if(NULL == cmcf_memory_pool_hdl)
            {
#ifdef ENABLE_RAM_ANALYSIS
                memset(cmcf_memory_pool, 0, CMCF_MEMORY_POOL_SIZE);
#endif
                DIAG_LOG_INFO(f_memman_logging_id, ("MEMMAN Min %u mhc %u mhsi %u binxml %u itc %u str %u alarm %u loc %u pool %u\n",
                                CMCF_MIN_POOL_SIZE,
                                MHC_CMI_MEM_SIZE,
                                MHSI_CMI_MEM_SIZE,
                                BINXML_CMI_MEM_SIZE,
                                CMCF_SYSTEM_ITC_MEM_USED,
                                CMCF_SYSTEMSTRING_MEM_SIZE,
                                CMCF_SYSTEMALARM_MEM_SIZE,
                                CMCF_SYSTEMLOCATOR_MEM_SIZE,
                                CMCF_MEMORY_POOL_SIZE));
                if(MEMMAN_API_STATUS_OK != (status = MEMMAN_INT_MemoryPoolCreateFixedSizeP(
                                                    &cmcf_memory_pool_hdl,
                                                    CMCF_MEMORY_POOL_NAME,
                                                    cmcf_memory_pool,
                                                    CMCF_MEMORY_POOL_SIZE)))
                {
                    DIAG_LOG_FATAL(f_memman_logging_id,
                                            ("MEMMAN_INT_MemoryPoolCreateFixedSizeP failed not expected"));
                }
            }
        }

        f_memman_user_cnt++;
        status = MEMMAN_API_STATUS_OK;



        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock(&memman_mutex))
        {
            DIAG_LOG_WARN(f_memman_logging_id,("SYSTEMUTIL_THR_MutexUnlock failed !!!\n"));
        }
    }


    DIAG_LOG_FN_EXIT(f_memman_logging_id, status);

    return status;

}

/*===========================================================================*/
/**
 * \brief Terminates the component client's library
 *
 * \return returns MEMMAN_API_STATUS_OK or MEMMAN_API_STATUS_FAILURE
 *
 * Terminates the component's client library
 */
/*===========================================================================*/
SYSTEM_STATUS MEMMAN_API_Term(void)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("MEMMAN_API_Term");
    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    /* CQ 1280947 */
    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&memman_mutex))
    {
        DIAG_LOG_ERROR(f_memman_logging_id,("SYSTEMUTIL_THR_MutexLock failed !!!\n"));
    }
    else
    {
        f_memman_user_cnt--;
        if (f_memman_user_cnt == 0u)
        {
            FreeMemoryNodes();
            MEMMAN_TermDiag();
        }

        status = MEMMAN_API_STATUS_OK;
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock(&memman_mutex))
        {
            DIAG_LOG_WARN(f_memman_logging_id,("SYSTEMUTIL_THR_MutexUnlock failed !!!\n"));
        }
    }
    DIAG_LOG_FN_EXIT(f_memman_logging_id, status);

    return (status);

}

/*===========================================================================*/
/**
 * \brief Returns component version string
 *
 * \param[out] pStaticVersionString null terminated version string
 * \return returns MEMMAN_OK
 *
 * Retrieves the standard component's version string, whose length cannot
 * exceed COMPONENT_MAX_VERSION_STRING_LENGTH
 */
/*===========================================================================*/
SYSTEM_STATUS MEMMAN_GetVersionString(char *pStaticVersionString)
{
    CREATE_VERSION_STRING(MEMMAN_NAME, __DATE__, MEMMAN_VERSION, pStaticVersionString);
    return (MEMMAN_API_STATUS_OK);
}


/*===========================================================================*/
/**
 * \brief Get memory size information of default pool.
 *
 * \param[in] infoType type of the information requested:
 *                1. MEMMAN_API_MemInfoBlockHeaderSize: size of a block header;
 *                2. ZERO : in error condition
 *
 *  \retval size a memory size in bytes.
 */
/*===========================================================================*/
uint32_t MEMMAN_API_GetMemorySize(MEMMAN_API_MemInfo infoType)
{
    uint32_t mem_size = 0;

    DIAG_DECLARE_FUNCTION("MEMMAN_API_GetMemorySize");

    if(MEMMAN_API_MemInfoBlockHeaderSize == infoType)
    {
        mem_size = HEAP_GetHeaderSize();/* CQ 1280947 */
    }

    DIAG_LOG_INFO(f_memman_logging_id, ("returning memory size:%ld", mem_size));

    DIAG_LOG_FN_EXIT(f_memman_logging_id, MEMMAN_API_STATUS_OK);

    return mem_size;
}

/************************************************************************************
 *
 *  Function Name : MEMMAN_API_MemoryPoolCreateFixedSizeP
 *
 *  Description   : Create a memory pool which will be used for memory management
 *                  for a particual client module. This call can either work with
 *                  a pre-allocated block of memory (if baseAddr given) or allocate
 *                  a block of memory using HEAP_Alloc(). This Memory block
 *                  is then used to create a partition, which will then be supplied
 *                  to the Heap implementation as a contiguous block of memory for
 *                  management.
 *
 *                  **NOTE**:Incase we need to allocate memory, then
 *                           CMCF_MEMORY_POOL_SIZE defined in cmcf_memman_internalt.h
 *                           needs to be modified accordingly as per the requirements
 *
 *  Parameters    : pool - Memory Pool that will be created.
 *                  name - Name to be associated with the pool
 *                  baseAddr - Client module can optionally use this to supply
 *                              its own block of data from which the pool can be
 *                              created.
 *                  maxSize -   Size of the memory pool supplied/to-be-created.
 *  Changes       : pool
 *  Returns       : MEMMAN_API_STATUS_OK        - SUCCESS
 *                : MEMMAN_API_STATUS_FAILURE   - FAILURE.
 *
 ************************************************************************************/
SYSTEM_STATUS  MEMMAN_API_MemoryPoolCreateFixedSizeP(
                            MEMMAN_API_MemoryPoolHandle **pool,
                            char *name,
                            void *baseAddr,
                            size_t maxSize)
{
    SYSTEM_STATUS                status = MEMMAN_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION(" MEMMAN_API_MemoryPoolCreateFixedSizeP");

    /* CQ 1280947 */
    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&memman_mutex))
    {
        DIAG_LOG_ERROR(f_memman_logging_id,("SYSTEMUTIL_THR_MutexLock failed !!!\n"));
    }
    else
    {
        /* Check if memman is initialized */
        if(f_memman_user_cnt == 0u)
        {
            status = MEMMAN_API_STATUS_UNINITIALIZED;
            DIAG_LOG_ERROR(f_memman_logging_id, ("Memman Not Initialized"));
        }
        else if((MEMMAN_API_STATUS_OK != (status = MEMMAN_INT_MemoryPoolCreateFixedSizeP(
                                                        pool,
                                                        name,
                                                        baseAddr,
                                                        maxSize))) &&
                (MEMMAN_API_STATUS_POOL_EXISTS != status))
        {
            DIAG_LOG_FATAL(f_memman_logging_id,
                                    ("MEMMAN_INT_MemoryPoolCreateFixedSizeP Failed not expected 0x%X", status));
        }
        else
        {
#ifdef ENABLE_MEMORY_CHECKER
            if(MEMMAN_API_STATUS_OK == status)
            {
                (*pool)->mem_leak_monitor_fag = 0;
                (*pool)->allocatedSize = 0;
                (*pool)->poolSize = maxSize;
                (*pool)->first = NULL;

                if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexInit(&((*pool)->memCheckMutex), NULL, NULL)))
                {
                    status = MEMMAN_API_STATUS_FAILURE;
                    DIAG_LOG_INFO(f_memman_logging_id,
                                 ("Mutex creation failed for memCheckMutex"));
                }
                else
                {
                    status = MEMMAN_API_STATUS_OK;
                    DIAG_LOG_INFO(f_memman_logging_id,
                                 ("Enable Memcheck Init Success "));
                }
            }
#else
            status = MEMMAN_API_STATUS_OK;
#endif

        }

        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock(&memman_mutex))
        {
            DIAG_LOG_WARN(f_memman_logging_id,("SYSTEMUTIL_THR_MutexUnlock failed !!!\n"));
        }
    }

    DIAG_LOG_FN_EXIT(f_memman_logging_id, status);
    return (status);
}

#ifdef ENABLE_MEMMAN_POOL_PROFILING
/************************************************************************************
 *
 *  Function Name : MEMMAN_API_PrintPoolStatus
 *
 *  Description   : Prints the below details of a given non-default memory pool.
 *                      1. Pool Name
 *                      2. Total Size of the Pool
 *                      3. Free Size of the Pool
 *                      4. Current usage size of the Pool
 *
 *  Parameters    : pool - Memory Pool handle
 *
 *  Returns       : MEMMAN_API_STATUS_OK            - SUCCESS
 *                : MEMMAN_API_STATUS_NULL_POINTER  - FAILURE
 *
 *  Sample Logs   : This API prints memory details in below format
 *                  |===================================================================|
 *                  |POOL_NAME                 TOTAL_SIZE    FREE_SIZE     USAGE_SIZE   |
 *                  |===================================================================|
 *                  |CMCF_POOL                 23564288      10607508      12956780     |
 *                   -------------------------------------------------------------------
 ************************************************************************************/
SYSTEM_STATUS MEMMAN_API_PrintPoolStatus(MEMMAN_API_MemoryPoolHandle *pool)
{
    SYSTEM_STATUS   status = MEMMAN_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("MEMMAN_API_PrintPoolStatus");
    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    printf("|===================================================================|\n");
    printf("|%-25s %-13s %-13s %-13s|\n","POOL_NAME", "TOTAL_SIZE","FREE_SIZE","USAGE_SIZE");
    printf("|===================================================================|\n");

    if(pool != NULL)
    {
        printf("|%-25s %-13u %-13u %-13u|\n",PNAME(pool),
                                             MEMMAN_API_GetMemorySizeP(pool, MEMMAN_API_MemInfoPoolTotalSize),
                                             MEMMAN_API_GetMemorySizeP(pool, MEMMAN_API_MemInfoPoolFreeSize),
                                             MEMMAN_API_GetMemorySizeP(pool, MEMMAN_API_MemInfoMaxAllocatedSize));
    }
    else
    {
        printf("|%-25s %-41s|\n",PNAME(pool),"NULL Handle,Can't Print Details...");
        status = MEMMAN_API_STATUS_NULL_POINTER;
    }
    printf(" ------------------------------------------------------------------- \n");

    DIAG_LOG_FN_EXIT(f_memman_logging_id, status);
    return status;
}

/************************************************************************************
 *
 *  Function Name : MEMMAN_API_PrintAllPoolStatus
 *
 *  Description   : Prints the below details of all Pools which are created using
 *                  MEMMAN_INT_MemoryPoolCreateFixedSizeP() Function.
 *                      1. Pool Name
 *                      2. Total Size of the Pool
 *                      3. Free Size of the Pool
 *                      4. Current usage size of the Pool
 *                  Clients of CMCF MEMMAN HEAP shall request MEMMAN_API_MemoryPoolCreateP()API to create memory pool.
 *                  It internally requests MEMMAN_API_MemoryPoolCreateFixedSizeP()-->MEMMAN_INT_MemoryPoolCreateFixedSizeP()
 *                  function to create the Pool.On successful creation of memory pool, the pool handles will be stored in
 *                  pool_list_head list.
 *                  When clients request this API, it prints the status of all created clients memory pool.
 *
 *  Parameters    : void
 *
 *  Returns       : void
 *
 *  Sample Logs   : This API prints memory details in below format
 *                  |======================================================================|
 *                  |#  POOL_NAME                 TOTAL_SIZE    FREE_SIZE     USAGE_SIZE   |
 *                  |======================================================================|
 *                  |1  CMCF_POOL                 23564288      10607508      12956780     |
 *                  |----------------------------------------------------------------------|
 *                  |2  IPCUTIL_MEMORY_POOL       524288        524288        0            |
 *                  |----------------------------------------------------------------------|
 *                  |3  ipc_tl                    10240         5348          4892         |
 *                  |----------------------------------------------------------------------|
 *
 ************************************************************************************/
void MEMMAN_API_PrintAllPoolStatus(void)
{
    uint32_t        count    =  0U;
    MEMPOOL_NODE*   poolList =  pool_list_head;

    DIAG_DECLARE_FUNCTION("MEMMAN_API_PrintPoolStatus");
    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    /*Print Pool Details*/
    printf("Total Number of Pools Allowed=%d, Available pools=%d\n",MEMMAN_API_NB_POOL_MAX,f_poolRegCount);

    printf("|======================================================================|\n");
    printf("|%-2s %-25s %-13s %-13s %-13s|\n","#","POOL_NAME", "TOTAL_SIZE","FREE_SIZE","USAGE_SIZE");
    printf("|======================================================================|\n");

    while(poolList != NULL)
    {
    /*Print all Created clients Pool Details*/
        printf("|%-2d %-25s %-13u %-13u %-13u|\n",++count,PNAME(&(poolList->poolHandle)),
                                                  MEMMAN_API_GetMemorySizeP(&(poolList->poolHandle), MEMMAN_API_MemInfoPoolTotalSize),
                                                  MEMMAN_API_GetMemorySizeP(&(poolList->poolHandle), MEMMAN_API_MemInfoPoolFreeSize),
                                                  MEMMAN_API_GetMemorySizeP(&(poolList->poolHandle), MEMMAN_API_MemInfoMaxAllocatedSize));
        printf("|----------------------------------------------------------------------|\n");

        /*Move to next element in the List*/
        poolList = poolList->next;
    }

    DIAG_LOG_FN_EXIT(f_memman_logging_id, status);
}
#endif /*ENABLE_MEMMAN_POOL_PROFILING*/

#ifdef ENABLE_MEMORY_CHECKER

static void MEMMAN_InternalCheckLeaks(MEMMAN_API_MemoryPoolHandle *pool)
{

    int totalPossibleLeak = 0;
    if ( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&(pool->memCheckMutex)) )
    {
        DIAG_LOG_ERROR(f_memman_logging_id,("Failed to lock mutex"));
    }
    else
    {
        MEM_CHECKER_PRINT_LEAKS("POOL STATISTICS Start: POSSIBLE LEAKS  : (%s) \n",pool->name);

        totalPossibleLeak = MemChecker_CheckLeaksLL(pool->first, pool->mem_leak_monitor_fag);

        MEM_CHECKER_PRINT_LEAKS("POOL STATISTICS End  : POSSIBLE LEAKS  : (%s)   totalPossibleLeak - %d\n",pool->name,totalPossibleLeak);

        if (SYSTEMUTIL_THR_MutexUnlock(&(pool->memCheckMutex) ) != SYSTEMUTIL_STATUS_OK)
        {
            DIAG_LOG_ERROR(f_memman_logging_id,("Failed to Unlock mutex"));
        }
    }



}

void MEMMAN_MemLeak_MonitorON(void)
{
    MEMPOOL_NODE* handle = NULL;

    MEM_CHECKER_PRINT_LEAKS("MEMMAN_MemLeak_MonitorON   called\n");

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&memman_mutex))
    {
        DIAG_LOG_ERROR(f_memman_logging_id,("SYSTEMUTIL_THR_MutexLock failed !!!\n"));
    }
    else
    {
        handle = pool_list_head;

        while(handle != NULL)
        {
            handle->poolHandle.mem_leak_monitor_fag = 1;
            handle = handle->next;
        }

        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock(&memman_mutex))
        {
            DIAG_LOG_WARN(f_memman_logging_id,("SYSTEMUTIL_THR_MutexUnlock failed !!!\n"));
        }

    }
}

void MEMMAN_MemLeak_MonitorOFF(void)
{
    MEMPOOL_NODE* handle = NULL;

    MEM_CHECKER_PRINT_LEAKS("MEMMAN_MemLeak_MonitorOFF   called . Printing leaks\n");

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&memman_mutex))
    {
        DIAG_LOG_ERROR(f_memman_logging_id,("SYSTEMUTIL_THR_MutexLock failed !!!\n"));
    }
    else
    {
        handle = pool_list_head;

        while(handle != NULL)
        {
            MEMMAN_InternalCheckLeaks(&(handle->poolHandle));
            handle->poolHandle.mem_leak_monitor_fag = 0;
            handle = handle->next;
        }

        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock(&memman_mutex))
        {
            DIAG_LOG_WARN(f_memman_logging_id,("SYSTEMUTIL_THR_MutexUnlock failed !!!\n"));
        }

    }
}


void* MEMMAN_API_AllocStaticP(MEMMAN_API_MemoryPoolHandle *pool,
                              uint32_t size )
{
    void* result = NULL;

    static int mallocCount = 0;


    DIAG_DECLARE_FUNCTION("MEMMAN_API_AllocStaticP");

    DIAG_LOG_FN_ENTRY(f_memman_logging_id);
    if(NULL != pool)
    {

        if ( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&(pool->memCheckMutex)) )
        {
            DIAG_LOG_ERROR(f_memman_logging_id,("Failed to lock mutex"));

        }
        else
        {
            do
            {
                result = HEAP_Alloc(pool->mem_pool_handle, size+(2*SIZE_OF_SIGNATURE) );

                if(NULL == result)
                {
                    MEM_CHECKER_LOG_ERROR("%s : %d(%s) :: FAILED size - %u + %u bytes \n",__FUNCTION__,__LINE__,pool->name,size,(2*SIZE_OF_SIGNATURE));
                    MemChecker_CheckSanityLL(pool->first);
                    break;
                }


                MemChecker_addHeadSign( (unsigned char *)result);
                result = MemChecker_addTailSign( (unsigned char *)result, size);
                MemChecker_AddPtrToLL(&(pool->first), result, size, pool->mem_leak_monitor_fag);
                pool->allocatedSize += (size+(2*SIZE_OF_SIGNATURE));

                MEM_CHECKER_LOG_INFO("Memanalysis %u : %s : Allocated 0x%x  %d %s \r\n",OSTimeGet(), __FUNCTION__,result,size,pool->name );


            }while(0);

            ++mallocCount;
            if(!(mallocCount % MEM_CHECK_FREQUENCY))
            {
                MemChecker_CheckSanityLL(pool->first);
                mallocCount = 0;
            }

            if (SYSTEMUTIL_THR_MutexUnlock(&(pool->memCheckMutex) ) != SYSTEMUTIL_STATUS_OK)
            {
                DIAG_LOG_ERROR(f_memman_logging_id,("Failed to Unlock mutex"));
            }
        }
    }
    else
    {
        DIAG_LOG_ERROR(f_memman_logging_id,("Invalid pool passed !!! "));
    }

    DIAG_LOG_FN_EXIT(f_memman_logging_id, 0);

#ifdef ENABLE_MEMORY_CHECKER_STACK_TRACE
    __cyg_profile_dump_trace(5,MemChecker_printf);
#endif

    return result;

}

void* MEMMAN_API_CallocStaticP(
                              MEMMAN_API_MemoryPoolHandle * pool,
                              uint32_t nbelem, uint32_t size)
{
    void * ptr = NULL;
    static int callocCount = 0;

    DIAG_DECLARE_FUNCTION("MEMMAN_API_CallocStaticP");

    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    /* CQ 1280947 : Check if parameters are valid */
    if( NULL != pool )
    {

        if ( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&(pool->memCheckMutex)) )
        {
            DIAG_LOG_ERROR(f_memman_logging_id,("Failed to lock mutex"));

        }
        else
        {
            size = (nbelem*size);

            //ptr = HEAP_Calloc(pool->mem_pool_handle, nbelem, size+(2*SIZE_OF_SIGNATURE));
            ptr = HEAP_Alloc(pool->mem_pool_handle, (size + (2*SIZE_OF_SIGNATURE)) );

            if(NULL == ptr)
            {
                MEM_CHECKER_LOG_ERROR("%s : %d(%s) :: FAILED size - %u + %u bytes\n",__FUNCTION__,__LINE__,pool->name,size,(2*SIZE_OF_SIGNATURE));
                MemChecker_CheckSanityLL(pool->first);

            }
            else
            {
                memset(((char *)ptr+SIZE_OF_SIGNATURE), 0, size);

                MemChecker_addHeadSign( (unsigned char *)ptr);
                ptr = MemChecker_addTailSign( (unsigned char *)ptr, size);
                MemChecker_AddPtrToLL(&(pool->first), ptr, size,pool->mem_leak_monitor_fag);
                pool->allocatedSize += (size+(2*SIZE_OF_SIGNATURE));

                ++callocCount;
                if(!(callocCount  % MEM_CHECK_FREQUENCY))
                {
                    MemChecker_CheckSanityLL(pool->first);
                    callocCount = 0;
                }

                MEM_CHECKER_LOG_INFO("Memanalysis %u : %s : Allocated 0x%x  %d %s \r\n",OSTimeGet(),__FUNCTION__,ptr,size,pool->name);

            }

            if (SYSTEMUTIL_THR_MutexUnlock(&(pool->memCheckMutex) ) != SYSTEMUTIL_STATUS_OK)
            {
                DIAG_LOG_ERROR(f_memman_logging_id,("Failed to Unlock mutex"));
            }


        }
    }
    else
    {
        DIAG_LOG_ERROR(f_memman_logging_id, ("Mempool is null"));
    }

    DIAG_LOG_FN_EXIT(f_memman_logging_id, MEMMAN_API_STATUS_OK);

#ifdef ENABLE_MEMORY_CHECKER_STACK_TRACE
    __cyg_profile_dump_trace(5, MemChecker_printf);
#endif

    return (ptr);
}


void* MEMMAN_API_ReallocStaticP(
                               MEMMAN_API_MemoryPoolHandle *pool,
                               void *old_ptr, uint32_t askedSize)
{
    void* result = NULL;
    unsigned int old_ptr_size = 0;
    static int reallocCount = 0;

    DIAG_DECLARE_FUNCTION("MEMMAN_API_ReallocStaticP");

    DIAG_LOG_FN_ENTRY(f_memman_logging_id);
    if(NULL != pool)
    {
        if ( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&(pool->memCheckMutex)) )
        {
            DIAG_LOG_ERROR(f_memman_logging_id,("Failed to lock mutex"));

        }
        else
        {
            do
            {

                if(old_ptr)
                {
                    result = HEAP_Realloc( pool->mem_pool_handle,
                                          ((unsigned char *)old_ptr - SIZE_OF_SIGNATURE),
                                           askedSize+(2*SIZE_OF_SIGNATURE) );

                    MEM_CHECKER_LOG_INFO("Memanalysis %u : %s : Freed 0x%x %s \r\n",OSTimeGet(),__FUNCTION__,old_ptr,pool->name);
                }
                else
                {
                    result = HEAP_Realloc( pool->mem_pool_handle,
                                           old_ptr,
                                           askedSize+(2*SIZE_OF_SIGNATURE) );
                }

                if(NULL == result)
                {
                    MEM_CHECKER_LOG_ERROR("%s : %d (%s):: FAILED size - %u + %u bytes \n",__FUNCTION__,__LINE__,pool->name,askedSize,(2*SIZE_OF_SIGNATURE));
                    MemChecker_CheckSanityLL(pool->first);
                    break;
                }


                if(old_ptr)
                {
                    if( MEMORY_CHECKER_SUCCESS != MemChecker_RemovePtrFromLL(&(pool->first), old_ptr, &old_ptr_size))
                    {
                        MEM_CHECKER_LOG_ERROR("ERROR DETECTED : MemChecker_RemovePtrFromLL returned Failure ptr(0x%x) Pool Name - %s\n",old_ptr,pool->name);
                    }

                   pool->allocatedSize -= ( old_ptr_size + (2*SIZE_OF_SIGNATURE) );

                    if( MEMORY_CHECKER_SUCCESS != MemChecker_checkHeadSign((unsigned char *)old_ptr) )
                    {
                        MEM_CHECKER_LOG_ERROR("ERROR DETECTED : Realloc Ptr(0x%x)  has an INVALID HEAD SIGNATURE  Pool Name - %s\n",old_ptr,pool->name);
                    }

                    if( MEMORY_CHECKER_SUCCESS != MemChecker_checkTailSign((unsigned char *)old_ptr, old_ptr_size ) )
                    {
                        MEM_CHECKER_LOG_ERROR("ERROR DETECTED : Realloc Ptr(0x%x) has an INVALID TAIL SIGNATURE Pool Name - %s\n",old_ptr,pool->name);
                    }

                }

                pool->allocatedSize += ( askedSize    + (2*SIZE_OF_SIGNATURE) );

                MemChecker_addHeadSign( (unsigned char *)result);
                result = MemChecker_addTailSign( (unsigned char *)result, askedSize);
                MemChecker_AddPtrToLL(&(pool->first), result, askedSize,pool->mem_leak_monitor_fag);

                MEM_CHECKER_LOG_INFO("Memanalysis %u : %s : Allocated 0x%x  %d %s \r\n",OSTimeGet(),__FUNCTION__,result,askedSize,pool->name);


            }while(0);

            ++reallocCount;
            if(!(reallocCount % MEM_CHECK_FREQUENCY))
            {
                MemChecker_CheckSanityLL(pool->first);
                reallocCount = 0;
            }


            if (SYSTEMUTIL_THR_MutexUnlock(&(pool->memCheckMutex) ) != SYSTEMUTIL_STATUS_OK)
            {
                DIAG_LOG_ERROR(f_memman_logging_id,("Failed to Unlock mutex"));
            }

        }

    }
    else
    {
        DIAG_LOG_ERROR(f_memman_logging_id,("Invalid pool passed !!! "));
    }


    DIAG_LOG_FN_EXIT(f_memman_logging_id, 0);

#ifdef ENABLE_MEMORY_CHECKER_STACK_TRACE
    __cyg_profile_dump_trace(5, MemChecker_printf);
#endif

    return result;

}


SYSTEM_STATUS MEMMAN_API_FreeStaticP(
                        MEMMAN_API_MemoryPoolHandle *pool,
                        void* ptr)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;
    HEAP_STATUS mem_mgr_status = HEAP_STATUS_FAILED;
    unsigned int old_ptr_size = 0;
    static int freeCount = 0;

    DIAG_DECLARE_FUNCTION("MEMMAN_API_FreeStaticP");

    DIAG_LOG_FN_ENTRY(f_memman_logging_id);
    if( NULL != pool && NULL != ptr )
    {

        if ( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&(pool->memCheckMutex)) )
        {
            DIAG_LOG_ERROR(f_memman_logging_id,("Failed to lock mutex"));

        }
        else
        {
            do
            {

                if( MEMORY_CHECKER_SUCCESS != MemChecker_checkHeadSign((unsigned char *)ptr) )
                {
                    MEM_CHECKER_LOG_ERROR("ERROR DETECTED : Ptr(0x%x) to be freed has an INVALID HEAD SIGNATURE Pool Name - %s\n",ptr,pool->name);
                    break;
                }

                if( MEMORY_CHECKER_SUCCESS != MemChecker_RemovePtrFromLL(&(pool->first), (unsigned char *)ptr, &old_ptr_size) )
                {
                    MEM_CHECKER_LOG_ERROR("ERROR DETECTED : MemChecker_RemovePtrFromLL returned Failure ptr(0x%x) Pool Name - %s\n",ptr,pool->name);
                    break;
                }

                if( MEMORY_CHECKER_SUCCESS != MemChecker_checkTailSign((unsigned char *)ptr, old_ptr_size ) )
                {
                    MEM_CHECKER_LOG_ERROR("ERROR DETECTED : Ptr(0x%x) to be freed has an INVALID TAIL SIGNATURE Pool Name - %s\n",ptr,pool->name);
                    break;
                }


                mem_mgr_status = HEAP_Free(pool->mem_pool_handle, ( ((unsigned char *)ptr) - SIZE_OF_SIGNATURE) );

                status = MapHeapStatusToMemman(mem_mgr_status);

                if(status == MEMMAN_API_STATUS_OK)
                {
                    pool->allocatedSize -= ( old_ptr_size + (2*SIZE_OF_SIGNATURE) );
                    MEM_CHECKER_LOG_INFO("Memanalysis %u : %s : Freed 0x%x %s\r\n",OSTimeGet(),__FUNCTION__,ptr,pool->name);
                }
                else
                {
                    MEM_CHECKER_LOG_ERROR("%s : ERROR Freeing 0x%x \n",__FUNCTION__,ptr);
                }

            }while(0);


            ++freeCount;
            if(!(freeCount % MEM_CHECK_FREQUENCY))
            {
                MemChecker_CheckSanityLL(pool->first);
                freeCount = 0;
            }

            if (SYSTEMUTIL_THR_MutexUnlock(&(pool->memCheckMutex) ) != SYSTEMUTIL_STATUS_OK)
            {
                DIAG_LOG_ERROR(f_memman_logging_id,("Failed to Unlock mutex"));
            }
        }

    }
    else
    {
        status = MEMMAN_API_STATUS_INVALID_PARAMETER;
        DIAG_LOG_ERROR(f_memman_logging_id,("Invalid input passed !!! "));
    }

    DIAG_LOG_FN_EXIT(f_memman_logging_id, 0);

#ifdef ENABLE_MEMORY_CHECKER_STACK_TRACE
    //__cyg_profile_dump_trace(5, MemChecker_printf);
#endif

    return status;

}

#else

void* MEMMAN_API_AllocStaticP(
                            MEMMAN_API_MemoryPoolHandle *pool,
                            uint32_t size )
{
    void* result = NULL;

    DIAG_DECLARE_FUNCTION("MEMMAN_API_AllocStaticP");

    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    /* CQ 1280947 */
    if (NULL != pool)
    {
        result = HEAP_Alloc(pool->mem_pool_handle, size);
    }
    else
    {
        DIAG_LOG_ERROR(f_memman_logging_id,("Invalid pool passed !!! "));
    }
    DIAG_LOG_FN_EXIT(f_memman_logging_id, result);

    return result;
}
void* MEMMAN_API_ReallocStaticP( MEMMAN_API_MemoryPoolHandle *pool,
                               void *old_ptr, uint32_t askedSize)
{
    void* result = NULL;

    DIAG_DECLARE_FUNCTION("MEMMAN_API_ReallocStaticP");

    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    /* CQ 1280947 */
    if (NULL != pool)
    {
        result = HEAP_Realloc(pool->mem_pool_handle,
                                 old_ptr, askedSize);
    }
    else
    {
        DIAG_LOG_ERROR(f_memman_logging_id,("Invalid pool passed !!! "));
    }

    DIAG_LOG_FN_EXIT(f_memman_logging_id, 0);

    return result;

}



SYSTEM_STATUS MEMMAN_API_FreeStaticP(
                        MEMMAN_API_MemoryPoolHandle *pool,
                        void* ptr)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;
    HEAP_STATUS mem_mgr_status = HEAP_STATUS_FAILED;

    DIAG_DECLARE_FUNCTION("MEMMAN_API_FreeStaticP");

    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    /* CQ 1280947 */
    if ((NULL != pool) && (NULL != ptr))
    {
        mem_mgr_status = HEAP_Free(pool->mem_pool_handle, ptr);
        status = MapHeapStatusToMemman(mem_mgr_status);
    }
    else
    {
        DIAG_LOG_ERROR(f_memman_logging_id,("Invalid input passed !!! "));
        status = MEMMAN_API_STATUS_INVALID_PARAMETER;
    }

    DIAG_LOG_FN_EXIT(f_memman_logging_id, status);

    return status;

}


void* MEMMAN_API_CallocStaticP(
                              MEMMAN_API_MemoryPoolHandle * pool,
                              uint32_t nbelem, uint32_t size)
{
    void * ptr = NULL;

    DIAG_DECLARE_FUNCTION("MEMMAN_API_CallocStaticP");

    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    /* CQ 1280947 : Check if parameters are valid */
    if( NULL != pool )
    {
        ptr = HEAP_Calloc(pool->mem_pool_handle, nbelem, size);
    }
    else
    {
        DIAG_LOG_ERROR(f_memman_logging_id, ("Mempool is null"));
    }

    DIAG_LOG_FN_EXIT(f_memman_logging_id, MEMMAN_API_STATUS_OK);
    return (ptr);
}

MEMMAN_API_Allocator *MEMMAN_API_CreateAllocatorP(MEMMAN_API_MemoryPoolHandle *pool,
                                                  uint32_t elemSize, uint32_t elemNumber,
                                                  uint32_t numberIncrement)
{
    MEMMAN_API_Allocator *allocator = NULL;

    DIAG_DECLARE_FUNCTION(("MEMMAN_API_CreateAllocatorP"));
    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    DIAG_LOG_PARAMS(f_memman_logging_id,("elemSize=%d,elemNumber=%d,numberIncrement=%d",elemSize,elemNumber,numberIncrement));

    if( pool != NULL)
    {
        allocator = MHWMemCreateAllocator(pool, elemSize, elemNumber, numberIncrement);
    }
    else
    {
        DIAG_LOG_ERROR(f_memman_logging_id,("Could not create Allocator. NULL Param..!"));
        return (MEMMAN_API_Allocator *) NULL;
    }

    DIAG_LOG_FN_EXIT("MEMMAN_API_CreateAllocatorP", MEMMAN_API_STATUS_OK);
    return allocator;
}

SYSTEM_STATUS MEMMAN_API_DestroyAllocatorP(MEMMAN_API_MemoryPoolHandle *pool,
                                           MEMMAN_API_Allocator *theAllocator)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_INVALID_PARAMETER;
    DIAG_DECLARE_FUNCTION(("MEMMAN_API_DestroyAllocatorP"));

    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    if ((NULL != pool) && (NULL != theAllocator))
    {
        status = MHWMemDestroyAllocator(pool, theAllocator);
    }
    else
    {
        DIAG_LOG_ERROR(f_memman_logging_id,("Invalid input passed !!! "));
        status = MEMMAN_API_STATUS_INVALID_PARAMETER;
    }

    DIAG_LOG_FN_EXIT("MEMMAN_API_DestroyAllocatorP", status);
    return status;
}

void   *MEMMAN_API_AllocElementP(MEMMAN_API_MemoryPoolHandle *pool,
                                      MEMMAN_API_Allocator *theAllocator)
{
    void   *elem = NULL;
    DIAG_DECLARE_FUNCTION(("MEMMAN_API_AllocElementP_TEST"));

    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    if ((NULL != pool) && (NULL != theAllocator))
    {
          elem = (void *) MHWMemAllocElement(pool, theAllocator);
    }
    else
    {
        DIAG_LOG_ERROR(f_memman_logging_id,("Invalid input passed !!! "));
    }

    DIAG_LOG_FN_EXIT("MEMMAN_API_AllocElementP", MEMMAN_API_STATUS_OK);
    return elem;
}


SYSTEM_STATUS MEMMAN_API_FreeElementP(MEMMAN_API_MemoryPoolHandle *pool,
                                      MEMMAN_API_Allocator *theAllocator,
                                      void *theElement)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_INVALID_PARAMETER;

    DIAG_DECLARE_FUNCTION(("MEMMAN_API_FreeElementP"));

    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    if ((NULL != pool) && (NULL != theAllocator) && (NULL != theElement))
    {
        status = MHWMemFreeElement(pool, theAllocator, theElement);
    }
    else
    {
        DIAG_LOG_ERROR(f_memman_logging_id,("Invalid input passed !!! "));
    }

    DIAG_LOG_FN_EXIT("MEMMAN_API_FreeElementP", status);
    return status;
}

#endif

SYSTEM_STATUS MEMMAN_API_MemoryPoolDestroyP(
                        MEMMAN_API_MemoryPoolHandle *pool)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;
    bool loop_ctrl_flag = false; /* Do Not Alter the value */
    HEAP_STATUS mem_mgr_status = HEAP_STATUS_FAILED;
    uint32_t    index = 0U;

    DIAG_DECLARE_FUNCTION("MEMMAN_API_MemoryPoolDestroyP");

    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    /* CQ 1280947 */
    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&memman_mutex))
    {
        DIAG_LOG_WARN(f_memman_logging_id,("SYSTEMUTIL_THR_MutexLock failed !!!\n"));
    }
    else
    {
        do
        {
            DIAG_LOG_FN_ENTRY(f_memman_logging_id);

            /* Check if memman is initialized */
            if(f_memman_user_cnt == 0u)
            {
                status = MEMMAN_API_STATUS_UNINITIALIZED;
                DIAG_LOG_ERROR(f_memman_logging_id, ("Memman Not Initialized"));
                break;
            }

            /* Check if parameters are valid */
            if (pool == NULL)
            {
                status = MEMMAN_API_STATUS_NULL_POINTER;
                DIAG_LOG_ERROR(f_memman_logging_id, ("Invalid input"));
                break;

            }

            PoolDeregister(pool);

            if (NULL != pool->malloc_memory)
            {
                HEAP_Free(cmcf_memory_pool_hdl->mem_pool_handle,
                              pool->malloc_memory);
            }

            /* CQ 1280947 */
            mem_mgr_status = HEAP_Destroy_Partition(pool->mem_pool_handle);
            status = MapHeapStatusToMemman(mem_mgr_status);
        }while(loop_ctrl_flag);

        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock(&memman_mutex))
        {
            DIAG_LOG_WARN(f_memman_logging_id,("SYSTEMUTIL_THR_MutexUnlock failed !!!\n"));
        }
    }

    DIAG_LOG_FN_EXIT(f_memman_logging_id, status);
    return (status);
}


SYSTEM_STATUS MEMMAN_API_MemoryPoolGetNameP(MEMMAN_API_MemoryPoolHandle *pool, char *dst)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_NULL_POINTER;

    DIAG_DECLARE_FUNCTION("MEMMAN_API_MemoryPoolGetNameP");
    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    if (pool == NULL)
    {
        DIAG_LOG_ERROR(f_memman_logging_id, ("Pool handle is null !!!"));
    }
    else
    {
        /* i dont think we need to lock the pool for reading data */
        strncpy(dst, PNAME(pool), MEMMAN_API_MAX_POOL_NAME_LEN);
        status = MEMMAN_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(f_memman_logging_id, status);
    return status;
}

uint32_t MEMMAN_API_GetMemorySizeP(MEMMAN_API_MemoryPoolHandle * pool, MEMMAN_API_MemInfo info_type)
{
    uint32_t result = 0U;

    DIAG_DECLARE_FUNCTION("MEMMAN_API_GetMemorySizeP");
    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    if (pool == NULL)
    {
#ifdef ENABLE_RAM_ANALYSIS
        MEM_ANALYSIS_LOG(("\n Pool handle is null !!!\n"));
#endif
        DIAG_LOG_ERROR(f_memman_logging_id, ("Pool handle is null !!!"));
    }
    else if ((info_type <= MEMMAN_API_MemInfoUNDEF) || (info_type >= MEMMAN_API_MemInfoLastValue))
    {
#ifdef ENABLE_RAM_ANALYSIS
        MEM_ANALYSIS_LOG(("\n info_type not in expected range %u !!!\n",info_type));
#endif
        DIAG_LOG_ERROR(f_memman_logging_id, ("info_type not in expected range %u !!!", info_type));
    }
    else
    {
        result = MemGetMemorySize(pool, info_type);
    }

    return result;
}

/************************************************************************************
 *
 *  Function Name : MEMMAN_INT_MemoryPoolCreateFixedSizeP
 *
 *  Description   : Create a memory pool which will be used for memory management
 *                  for a particual client module. This call can either work with
 *                  a pre-allocated block of memory (if baseAddr given) or allocate
 *                  a block of memory using HEAP_Alloc(). This Memory block
 *                  is then used to create a partition, which will then be supplied
 *                  to the Heap implementation as a contiguous block of memory for
 *                  management.
 *
 *                  **NOTE**:Incase we need to allocate memory, then
 *                           CMCF_MEMORY_POOL_SIZE defined in cmcf_memman_internalt.h
 *                           needs to be modified accordingly as per the requirements
 *
 *  Parameters    : pool - Memory Pool that will be created.
 *                  name - Name to be associated with the pool
 *                  baseAddr - Client module can optionally use this to supply
 *                              its own block of data from which the pool can be
 *                              created.
 *                  maxSize -   Size of the memory pool supplied/to-be-created.
 *  Changes       : pool
 *  Returns       : MEMMAN_API_STATUS_OK        - SUCCESS
 *                : MEMMAN_API_STATUS_FAILURE   - FAILURE.
 *
 ************************************************************************************/
static SYSTEM_STATUS MEMMAN_INT_MemoryPoolCreateFixedSizeP(
                            MEMMAN_API_MemoryPoolHandle **pool,
                            char *name,
                            void *baseAddr,
                            uint32_t maxSize)
{
    MEMMAN_API_MemoryPoolHandle* poolHandle = NULL;
    MEMMAN_API_MemoryPoolHandle  poolHandleNode;
    char                         poolName[MEMMAN_API_MAX_POOL_NAME_LEN] = {0};
    SYSTEM_STATUS                status = MEMMAN_API_STATUS_FAILURE;
    bool                         loop_ctrl_flag = false; /* Do Not Alter the value */
    HEAP_STATUS                  heap_status = HEAP_STATUS_FAILED;
    void                         *block_ptr = NULL;

    DIAG_DECLARE_FUNCTION(" MEMMAN_INT_MemoryPoolCreateFixedSizeP");

    memset(&poolHandleNode, 0 , sizeof(poolHandleNode));

    do
    {
        DIAG_LOG_FN_ENTRY(f_memman_logging_id);

        /* Check if parameters are valid */
        if (name == NULL)
        {
            status = MEMMAN_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(f_memman_logging_id,
                          ("attempt to create pool with NULL name"));
            break;
        }

        /* CQ 1280947 */
        if (pool == NULL)
        {
            status = MEMMAN_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(f_memman_logging_id,
                          ("Invalid pool pointer passed "));
            break;
        }

        PoolNameReformat(poolName,(const char *) name);

        /* Look if a pool already existing  with the same name */
        poolHandle = PoolRegistryLookup(poolName);
        if (poolHandle != NULL)
        {
            *pool = poolHandle;
            status = MEMMAN_API_STATUS_POOL_EXISTS;
            DIAG_LOG_ERROR(f_memman_logging_id,
                         ("Pool with name %s already exist", poolHandle->name));

            break;
        }
        DIAG_LOG_ASSERT_NOT_EQUAL(INVALID_COMP_ID,f_poolRegCount,(MEMMAN_API_NB_POOL_MAX-1U));
        if(f_poolRegCount == (MEMMAN_API_NB_POOL_MAX-1U))
        {
            status = MEMMAN_API_STATUS_NO_MORE_MEMORY;
            DIAG_LOG_ERROR(f_memman_logging_id,
                         ("Max num of pools supported limit reached"));

            break;
        }

        /* Allocate the buffer here incase user has not done */
        if (NULL == baseAddr)
        {
            poolHandleNode.malloc_memory = HEAP_Alloc(cmcf_memory_pool_hdl->mem_pool_handle, maxSize);

            if (NULL == poolHandleNode.malloc_memory)
            {
                status = MEMMAN_API_STATUS_NO_MORE_MEMORY;
                DIAG_LOG_ERROR(f_memman_logging_id,
                             ("HEAP_Alloc failed !!!"));

                break;
            }
            block_ptr = poolHandleNode.malloc_memory;
        }
        else
        {
            /* reset to NULL so that we don't have to free any memory */
            poolHandleNode.malloc_memory = NULL;
            block_ptr = baseAddr;
        }

        /* CQ 1280947 : create a partition with the below laying memory manager , this
           can shall be replaced when we want to use a different memory manager */
        heap_status = HEAP_Create_Partition(block_ptr, maxSize,
                                            &(poolHandleNode.mem_pool_handle));
        if(heap_status != HEAP_STATUS_OK)
        {
            DIAG_LOG_ERROR(f_memman_logging_id,
                          ("HEAP_Create_Partition failed !!!"));
            status = MapHeapStatusToMemman(heap_status);

            if (NULL != poolHandleNode.malloc_memory)
            {
                HEAP_Free(cmcf_memory_pool_hdl->mem_pool_handle,
                          poolHandleNode.malloc_memory);
            }
            break;
        }

        strncpy(poolHandleNode.name,
                name,
                (MEMMAN_API_MAX_POOL_NAME_LEN-1U));

        poolHandleNode.name[MEMMAN_API_MAX_POOL_NAME_LEN-1U] = '\0';

        /* save partition details */
        if(MEMMAN_API_STATUS_OK != PoolRegister(&poolHandleNode, pool))
        {
            status = MEMMAN_API_STATUS_FAILURE;
            DIAG_LOG_ERROR(f_memman_logging_id,
                              ("Failed to save partition details"));

            HEAP_Destroy_Partition(poolHandleNode.mem_pool_handle);

            if (NULL != poolHandleNode.malloc_memory)
            {
                HEAP_Free(cmcf_memory_pool_hdl->mem_pool_handle,
                              poolHandleNode.malloc_memory);
            }
            break;
        }

        status = MEMMAN_API_STATUS_OK;
        DIAG_LOG_INFO(f_memman_logging_id, ("name = %s, pool = 0x%x\n",
                                            (char *)poolHandleNode.name,
                                            *pool));
    }while(loop_ctrl_flag);

    DIAG_LOG_FN_EXIT(f_memman_logging_id, status);
    return (status);
}

#ifdef ENABLE_MEMMAN_POOL_STATS
void MEMMAN_TEST_PrintStats(MEMMAN_API_MemoryPoolHandle *pool, char* func, int line)
{
    uint32_t mem_value1 = 0;
    uint32_t mem_value2 = 0;
    uint32_t mem_value3 = 0;
    uint32_t mem_value4 = 0;

    DIAG_DECLARE_FUNCTION("MEMMAN_TEST_PrintStats");
    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    mem_value1 = MEMMAN_API_GetMemorySizeP(pool, MEMMAN_API_MemInfoPoolFreeSize);
    mem_value2 = MEMMAN_API_GetMemorySizeP(pool, MEMMAN_API_MemInfoPoolTotalSize);
    mem_value3 = MEMMAN_API_GetMemorySizeP(pool, MEMMAN_API_MemInfoBlockHeaderSize);
    mem_value4 = MEMMAN_API_GetMemorySizeP(pool, MEMMAN_API_MemInfoMaxAllocatedSize);

    DIAG_LOG_ERROR(f_memman_logging_id, ("FU %s line %u Fre %u Tot %u Head %u Allocd %u",
                                         func,
                                         line,
                                         mem_value1,
                                         mem_value2,
                                         mem_value3,
                                         mem_value4));
#ifdef ENABLE_RAM_ANALYSIS
    MEM_ANALYSIS_LOG(("\n ==================CMCF Total Size = %d bytes=========\n",mem_value2));
    MEM_ANALYSIS_LOG(("\n ==================CMCF Free Size = %d bytes===========\n",mem_value1));
#endif
}
void MEMMAN_PrintStats (void)
{
    MEMMAN_TEST_PrintStats(cmcf_memory_pool_hdl,__FUNCTION__,__LINE__);
}

#ifdef ENABLE_RAM_ANALYSIS

void MEMMAN_PoolBreakup (void)
{
    MEM_ANALYSIS_LOG(("\n CMCF_MEMORY_POOL_SIZE                    :   %d bytes\n",CMCF_MEMORY_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n CMCF_MIN_POOL_SIZE                       :   %d kbytes\n",CMCF_MIN_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n MHC_CMI_MEM_SIZE                         :   %d kbytes\n",MHC_CMI_MEM_SIZE));
    MEM_ANALYSIS_LOG(("\n MHSI_CMI_MEM_SIZE                        :   %d kbytes\n",MHSI_CMI_MEM_SIZE));
    MEM_ANALYSIS_LOG(("\n BINXML_CMI_MEM_SIZE                      :   %d kbytes\n",BINXML_CMI_MEM_SIZE));
    MEM_ANALYSIS_LOG(("\n MDM_RMD_MEM_USAGE                        :   %d kbytes\n",MDM_RMD_MEM_USAGE));
    MEM_ANALYSIS_LOG(("\n GSA_CMDC_PLUGIN_MEM_USAGE                :   %d kbytes\n",GSA_CMDC_PLUGIN_MEM_USAGE));
    MEM_ANALYSIS_LOG(("\n CMDC_CLIENT_MEM_USAGE                    :   %d kbytes\n",CMDC_CLIENT_MEM_USAGE));
    MEM_ANALYSIS_LOG(("\n CMCF_SYSTEM_ITC_MEM_USED                 :   %d kbytes\n",CMCF_SYSTEM_ITC_MEM_USED));
    MEM_ANALYSIS_LOG(("\n MDM_THUMBNAIL_MEM_USAGE                  :   %d kbytes\n",MDM_THUMBNAIL_MEM_USAGE));
    MEM_ANALYSIS_LOG(("\n CMCF_SYSTEMSTRING_MEM_SIZE               :   %d kbytes\n",CMCF_SYSTEMSTRING_MEM_SIZE));
    MEM_ANALYSIS_LOG(("\n CMCF_SYSTEMALARM_MEM_SIZE                :   %d kbytes\n",CMCF_SYSTEMALARM_MEM_SIZE));
    MEM_ANALYSIS_LOG(("\n CMCF_SYSTEMLOCATOR_MEM_SIZE              :   %d kbytes\n",CMCF_SYSTEMLOCATOR_MEM_SIZE));
    MEM_ANALYSIS_LOG(("\n SSM_UPNP_MEM_SIZE                        :   %d kbytes\n",SSM_UPNP_MEM_SIZE));
    MEM_ANALYSIS_LOG(("\n UPNP_CMC_MEM_SIZE                        :   %d kbytes\n",UPNP_CMC_MEM_SIZE));
    MEM_ANALYSIS_LOG(("\n NAVIGATOR_XML_MEM_SIZE                   :   %d kbytes\n",NAVIGATOR_XML_MEM_SIZE));
    MEM_ANALYSIS_LOG(("\n NAVIGATOR_PLUGIN_MEM_SIZE                :   %d kbytes\n",NAVIGATOR_PLUGIN_MEM_SIZE));
    MEM_ANALYSIS_LOG(("\n CD_RUM_MEM_SIZE                          :   %d kbytes\n",CD_RUM_MEM_SIZE));
    MEM_ANALYSIS_LOG(("\n CD_VNC_MEM_SIZE                          :   %d kbytes\n",CD_VNC_MEM_SIZE));
    MEM_ANALYSIS_LOG(("\n CD_UMR_MEM_SIZE                          :   %d kbytes\n",CD_UMR_MEM_SIZE));
    MEM_ANALYSIS_LOG(("\n CD_UMS_MEM_SIZE                          :   %d kbytes\n",CD_UMS_MEM_SIZE));
    MEM_ANALYSIS_LOG(("\n HTTP_CURL_MEM_USAGE                      :   %d kbytes\n",HTTP_CURL_MEM_USAGE));
    MEM_ANALYSIS_LOG(("\n HTTP_CURL_ASYNC_MEM_USAGE                :   %d kbytes\n",HTTP_CURL_ASYNC_MEM_USAGE));
    MEM_ANALYSIS_LOG(("\n MEMORY_IPC_FW                            :   %d kbytes\n",MEMORY_IPC_FW));
    MEM_ANALYSIS_LOG(("\n MDM_CHANNELLOGO_MEM_USAGE                :   %d kbytes\n",MDM_CHANNELLOGO_MEM_USAGE));
    MEM_ANALYSIS_LOG(("\n DUPM_MEM_POOL_SIZE                       :   %d kbytes\n",DUPM_MEM_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n PRMC_MEM_POOL_SIZE                       :   %d kbytes\n",PRMC_MEM_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n PRV_MEM_POOL_SIZE                        :   %d kbytes\n",PRV_MEM_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n PANORAMA_AGENT_MEM_USAGE                 :   %d kbytes\n",PANORAMA_AGENT_MEM_USAGE));
    MEM_ANALYSIS_LOG(("\n METADATA_AGGR_MEM_POOL_SIZE              :   %d kbytes\n",METADATA_AGGR_MEM_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n HTTP_SERVER_POOL_SIZE                    :   %d kbytes\n",HTTP_SERVER_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n GSA_DVR_PLUGIN_POOL_SIZE                 :   %d kbytes\n",GSA_DVR_PLUGIN_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n VWS_PROXY_MEM_SIZE                       :   %d kbytes\n",VWS_PROXY_MEM_SIZE));
    MEM_ANALYSIS_LOG(("\n PPM_MEM_POOL_SIZE                        :   %d kbytes\n",PPM_MEM_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n METADATA_SERVICES_PPSC_MEM_POOL_SIZE     :   %d kbytes\n",METADATA_SERVICES_PPSC_MEM_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n HEP_CLIENT_MEM_USAGE                     :   %d kbytes\n",HEP_CLIENT_MEM_USAGE));
    MEM_ANALYSIS_LOG(("\n SSM_POOL_SIZE                            :   %d kbytes\n",SSM_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n NCM_POOL_SIZE                            :   %d kbytes\n",NCM_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n DHCP_POOL_SIZE                           :   %d kbytes\n",DHCP_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n CEBH_MEM_USAGE_IN_KB                     :   %d kbytes\n",CEBH_MEM_USAGE_IN_KB));
    MEM_ANALYSIS_LOG(("\n GSA_LOCALSI_PLUGIN_POOL_SIZE             :   %d kbytes\n",GSA_LOCALSI_PLUGIN_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n DSAM_POOL_SIZE                           :   %d kbytes\n",DSAM_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n CMCF_SYSTEMTIME_POOL_SIZE                :   %d kbytes\n",CMCF_SYSTEMTIME_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n NS_MEM_SIZE                              :   %d kbytes\n",NS_MEM_SIZE));
    MEM_ANALYSIS_LOG(("\n HTTP_SERVER_AGENT_POOL_SIZE              :   %d kbytes\n",HTTP_SERVER_AGENT_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n DATAPROVIDER_MEM_POOL_SIZE               :   %d kbytes\n",DATAPROVIDER_MEM_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n DIAL_SERVER_MEM_POOL_SIZE                :   %d kbytes\n",DIAL_SERVER_MEM_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n WATERMARK_POOL_SIZE                      :   %d kbytes\n",WATERMARK_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n NUANCE_MEM_POOL_SIZE                     :   %d kbytes\n",NUANCE_MEM_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n HNSM_MEM_POOL_SIZE                       :   %d kbytes\n",HNSM_MEM_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n VCPWSC_MEM_POOL_SIZE                     :   %d kbytes\n",VCPWSC_MEM_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n CLOUD_SYNC_MEM_POOL_SIZE                 :   %d kbytes\n",CLOUD_SYNC_MEM_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n LINEAR_DAI_MEM_POOL_SIZE                 :   %d kbytes\n",LINEAR_DAI_MEM_POOL_SIZE));
    MEM_ANALYSIS_LOG(("\n EMS_MEM_POOL_SIZE                        :   %d kbytes\n",EMS_MEM_POOL_SIZE));
}
#endif
#endif /* ENABLE_MEMMAN_POOL_STATS */

