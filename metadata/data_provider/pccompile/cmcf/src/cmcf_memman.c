/*****************************************************************************
* Copyright (c) NDS Limited 2005
*
* P R O P R I E T A R Y  & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
* Project Name     : MH Core
* Task/Module Name : Common Middleware Components Framework.
* File Name        : cmcf_memman.c
* Author           : SriLakshmiKanthi.S
* Originated       :
*
* Description      : Interface to allocate and free dynamic memory.
*
******************************************************************************/
/* ANSI includes */
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include <ucos.h>
#include <semaphore.h>
#include "stdbool.h"

/* General includes */
#include "type.h"

/* Intramodule includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "coredbg.h"

/* Intermodule includes */
#include "system_common.h"
#include "memman_common.h"
#include "memman_api.h"
#include "mem_defs.h"
#include "memman.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "diag_log.h"

extern sem_t g_db_memory_sem;

/* Component id for debug logs */
static uint8_t f_memman_logging_id;

/* memman initialization should happen only once */
static uint32_t      f_memman_init_flag = 0;
static MEMPOOL_NODE  MemManArray[MEMMAN_API_NB_POOL_MAX];
static MEMPOOL_NODE* pool_list_head = (MEMPOOL_NODE *) NULL;
static MEMPOOL_NODE* pool_list_end = (MEMPOOL_NODE *) NULL;
static uint8_t       f_poolRegCount = 0U;

/*******************************STATIC FUNCTIONS*******************************/

static SYSTEM_STATUS MEMMAN_InitDiag(void);

static void PoolNameReformat(char *dst, const char *src);

static MEMMAN_API_MemoryPoolHandle *PoolRegistryLookup(char *name);

static SYSTEM_STATUS PoolRegister(MEMMAN_API_MemoryPoolHandle *handle,
                                  MEMMAN_API_MemoryPoolHandle **pool_handle);

static void PoolDeregister(MEMMAN_API_MemoryPoolHandle *handle);

static void MemNodePush(FREE_LIST *self, void *linkable);

static void *MemNodePop(FREE_LIST *self);

static void InitMemoryNodes(void);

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
    static bool   memman_diag_initialized = false ;
    uint32_t      memman_logging_id = MEMMAN_COMP_ID;
    if(!memman_diag_initialized)
    {
        status = DIAG_LOG_RegisterTraceSegment(
                                        (const char*)"CMCF_MemMan",
                                        0,
                                        NULL,
                                        &memman_logging_id);
        if(status == DIAG_LOG_STATUS_SUCCESS)
        {
            f_memman_logging_id = (uint8_t)memman_logging_id;
            memman_diag_initialized = true;
        }
    }

    return(status);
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
    while((handle != NULL) && (handle->poolHandle.name != name))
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

        DIAG_LOG_FN_EXIT(f_memman_logging_id, status);

    }while(false);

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

    DIAG_DECLARE_FUNCTION("PoolDeregister");
    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    if(handle != NULL)
    {
        prev = pool_list_head;
        ptr = pool_list_head;

        if( &(pool_list_head->poolHandle) == handle ) /* Delete head node */
        {
            pool_list_head = pool_list_head->next;
            if( &(pool_list_end->poolHandle) == handle )    /* List size = 1 */
            {
                pool_list_end = pool_list_end->next;
            }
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
    else
    {
        DIAG_LOG_WARN(f_memman_logging_id, ("given input handle is NULL"));
    }
    DIAG_LOG_FN_EXIT(f_memman_logging_id, 0);
}

/*===========================================================================*/
/**
 * \brief Create an additional memory pool.
 *
 * \param[out] pool a pointer to the newly allocated block.
 *             NULL if the block could not be allocated.
 * \param[in] name memory pool name.
 * \param[in] baseAddr memory pool base address.
 * \param[in] maxSize maximum size of the memory pool.
 *
 * \retval #MEMMAN_API_STATUS_OK if successful.
 * \retval #MEMMAN_API_STATUS_POOL_EXISTS pool already created, sharing it.
 * \retval #MEMMAN_API_STATUS_INVALID_PARAMETER invalid input.
 * \retval #MEMMAN_API_STATUS_FAILURE internal error.
 * \retval #MEMMAN_API_STATUS_NO_MORE_MEMORY not enough memory.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS  MEMMAN_API_MemoryPoolCreateFixedSizeP(
                            MEMMAN_API_MemoryPoolHandle **pool,
                            char *name,
                            void *baseAddr,
                            uint32_t maxSize )
{
    MEMMAN_API_MemoryPoolHandle* poolHandle = NULL;
    MEMMAN_API_MemoryPoolHandle  poolHandleNode;
    char                         poolName[MEMMAN_API_MAX_POOL_NAME_LEN];
    SYSTEM_STATUS                status = MEMMAN_API_STATUS_FAILURE;
    void*                        partition_tag;

    DIAG_DECLARE_FUNCTION(" MEMMAN_API_MemoryPoolCreateFixedSizeP");
    do
    {
        DIAG_LOG_FN_ENTRY(f_memman_logging_id);

        /* Check if memman is initialized */
        if(!f_memman_init_flag)
        {
            status = MEMMAN_API_STATUS_UNINITIALIZED;
            DIAG_LOG_ERROR(f_memman_logging_id, ("Memman Not Initialized"));
            break;
        }

        /* Check if parameters are valid */
        if (name == NULL)
        {
            status = MEMMAN_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(f_memman_logging_id,
                          ("attempt to create pool with NULL name"));
            break;
        }
        PoolNameReformat(poolName,(const char *) name);
        /* Look if a pool already existing  with the same name */
        poolHandle = PoolRegistryLookup(poolName);
        if (poolHandle != NULL)
        {
            *pool = NULL;
            status = MEMMAN_API_STATUS_POOL_EXISTS;
            DIAG_LOG_ERROR(f_memman_logging_id,
                         ("Pool with name %s already exist", poolHandle->name));
            break;
        }
        if(f_poolRegCount == (MEMMAN_API_NB_POOL_MAX-1U))
        {
            status = MEMMAN_API_STATUS_NO_MORE_MEMORY;
            DIAG_LOG_INFO(f_memman_logging_id,
                         ("Max num of pools supported limit reached"));
            break;
        }
        if (baseAddr == NULL)
        {
            /* client is expected to increase CMI memory by maxSize */
            poolHandleNode.dynMemAddr = APIPseudoMalloc(maxSize);

            if(poolHandleNode.dynMemAddr == NULL)
            {
                status = MEMMAN_API_STATUS_NO_MORE_MEMORY;
                DIAG_LOG_ERROR(f_memman_logging_id, ("Failed to allocate memory"));
                break;
            }
            status = APIPartitionRequest(&partition_tag,
                                          maxSize, poolHandleNode.dynMemAddr);
            if(OK != status)
            {
                APIPseudoFree(poolHandleNode.dynMemAddr);
                status = MEMMAN_API_STATUS_FAILURE;
                DIAG_LOG_ERROR(f_memman_logging_id,
                              ("Failed to create partition"));
                break;

            }
        }
        else
        {
            /* maxSize shouldnt exceed the size of array whose baseAddr is passed*/
            status = APIPartitionRequest(&partition_tag, maxSize, baseAddr);
        }
        if(OK == status)
        {
            strncpy(poolHandleNode.name,
                    name,
                    (MEMMAN_API_MAX_POOL_NAME_LEN-1U));
            poolHandleNode.name[MEMMAN_API_MAX_POOL_NAME_LEN-1U] = '\0';
            poolHandleNode.ucount = 1U;  /* shared pools are not supported */
            poolHandleNode.userBaseAddr = baseAddr;
            poolHandleNode.maxSize = maxSize;
            poolHandleNode.partition_tag = partition_tag;
            /* save partition details */
            if(MEMMAN_API_STATUS_OK != PoolRegister(&poolHandleNode, pool))
            {
                if(NULL != poolHandleNode.dynMemAddr)
                {
                    APIPseudoFree(poolHandleNode.dynMemAddr);
                }
                status = MEMMAN_API_STATUS_FAILURE;
                DIAG_LOG_ERROR(f_memman_logging_id,
                                  ("Failed to save partition details"));
                break;
            }
            status = MEMMAN_API_STATUS_OK;
            DIAG_LOG_INFO(f_memman_logging_id,
                             ("Pool nm:%s base addr:%p size:%d tag:%p",
                             poolHandleNode.name,
                             poolHandleNode.userBaseAddr,
                             poolHandleNode.maxSize,
                             poolHandleNode.partition_tag));
        }

        DIAG_LOG_FN_EXIT(f_memman_logging_id, status);

    }while(false);

    return (status);
}

/*===========================================================================*/
/**
 * \brief Destroy a memory pool.
 *
 * \param[in] pool handle of the memory pool.
 *
 * \retval #MEMMAN_API_STATUS_OK is successful.
 * \retval #MEMMAN_API_STATUS_NULL_POINTER \e pool is a null pointer.
 * \retval #MEMMAN_API_STATUS_POOL_STILL_SHARED the pool is still being shared.
 * \retval #MEMMAN_API_STATUS_FAILURE internal error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MEMMAN_API_MemoryPoolDestroyP(
                        MEMMAN_API_MemoryPoolHandle *pool)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("MEMMAN_API_MemoryPoolDestroyP");
    do
    {
        DIAG_LOG_FN_ENTRY(f_memman_logging_id);

        /* Check if memman is initialized */
        if(!f_memman_init_flag)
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

        status = APIPartitionRelease(pool->partition_tag);
        if (OK != status)
        {
            DIAG_LOG_ERROR(f_memman_logging_id, ("Failed to destroy pool"));
            status = MEMMAN_API_STATUS_FAILURE;
            break;
        }

        PoolDeregister(pool);

        /* dynamic memory allocation was done */
        if(pool->userBaseAddr == NULL)
        {
            APIPseudoFree(pool->dynMemAddr);
        }

        pool = NULL;
        DIAG_LOG_FN_EXIT(f_memman_logging_id, status);

    }while(false);

    return (status);
}
#if 1
/*===========================================================================*/
/**
 * \brief Allocate a moveable block, in non-default memory pool.
 *
 * \param[in] pool memory pool handle.
 * \param[in] size block size in bytes.
 *
 * \retval handle a handle on the newly allocated block.
 *         NULL if the block could not be allocated.
 *
 */
/*===========================================================================*/
void * MEMMAN_API_AllocStaticP(
                            MEMMAN_API_MemoryPoolHandle *pool,
                            uint32_t size )
{
    void *  tag = NULL;
    STATUS status = OK;

    DIAG_DECLARE_FUNCTION("MEMMAN_API_AllocFixedSizeP");
    do
    {
        /* Check if memman is initialized */
        if(!f_memman_init_flag)
        {
            DIAG_LOG_ERROR(f_memman_logging_id, ("Memman Not Initialized"));
            break;
        }

        /* Check if parameters are valid */
        if( NULL == pool )
        {
            DIAG_LOG_ERROR(f_memman_logging_id, ("Mempool is null"));
            break;
        }
        DIAG_LOG_INFO(f_memman_logging_id,
                     ("Pool:%p nm:%s baseaddr:%p size:%d tag:%p memtag:%p size:%d",
                     pool, pool->name, pool->userBaseAddr, pool->maxSize,
                     pool->partition_tag, tag, size));

        status = APIMemoryRequestInPartition(pool->partition_tag,
                                             &tag,
                                             NO_DISCARD,
                                             size);
        if(OK != status)
        {
            tag = NULL;
            DIAG_LOG_FATAL(f_memman_logging_id, ("Memory request failed"));
            break;
        }
        DIAG_LOG_INFO(f_memman_logging_id,
                     ("nm:%s baseaddr:%p size:%d tag:%p memtag:%p status:%d size:%d",
                     pool->name, pool->userBaseAddr, pool->maxSize,
                     pool->partition_tag, tag, status, size));
    }while(false);

    return (tag);
}

/*===========================================================================*/
/**
 * \brief Free a moveable block, in non-default memory pool.
 *
 * \param[in] pool memory pool handle.
 * \param[in] handle handle on the block.
 *
 * \retval #MEMMAN_API_STATUS_OK if block was successfully freed.
 * \retval #MEMMAN_API_STATUS_NULL_POINTER \e pool or \e handle is null
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MEMMAN_API_FreeStaticP(
                        MEMMAN_API_MemoryPoolHandle *pool,
                        void * handle)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_NULL_POINTER;
    UBYTE         err;

    DIAG_DECLARE_FUNCTION("MEMMAN_API_FreeP");
    do
    {
        /* CQ: 898656 */
        sem_wait(&g_db_memory_sem);

        /* Check if memman is initialized */
        if(!f_memman_init_flag)
        {
            status = MEMMAN_API_STATUS_UNINITIALIZED;
            DIAG_LOG_ERROR(f_memman_logging_id, ("Memman Not Initialized"));
            break;
        }

        /* Check if parameters are valid */
        if((NULL != pool) && (NULL != handle))
        {
            status = APIMemoryReleaseInPartition(pool->partition_tag, handle);
            if(OK != status)
            {
                status = MEMMAN_API_STATUS_FAILURE;
                DIAG_LOG_ERROR(f_memman_logging_id, ("Memory release failed"));
                break;
            }
            status = MEMMAN_API_STATUS_OK;
        }

        sem_post(&g_db_memory_sem);
    }while(false);

    return (status);
}
#endif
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
        DIAG_LOG_WARN(f_memman_logging_id, ("No more memory"));
    }
    else
    {
        linkable = self->top;
        self->top = linkable->next;
        linkable->next = NULL;
        self->item_count -= 1;
    }

    DIAG_LOG_FN_EXIT(f_memman_logging_id, linkable);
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
 * \brief Initialises the component client's library
 *
 * \return returns MEMMAN_API_STATUS_OK or MEMMAN_API_STATUS_FAILURE
 *
 * Initializes the component's client library
 */
/*===========================================================================*/
SYSTEM_STATUS MEMMAN_API_Init(void)
{
    DIAG_DECLARE_FUNCTION("MEMMAN_API_Init");

    (void)MEMMAN_InitDiag();
    DIAG_LOG_FN_ENTRY(f_memman_logging_id);

    if(!f_memman_init_flag)
    {
        InitMemoryNodes();
        DIAG_LOG_INFO(f_memman_logging_id, ("Memman init called for first time"));
    }
    else
    {
        DIAG_LOG_WARN(f_memman_logging_id, ("memman init flag is true already"));
    }
    f_memman_init_flag++;

    DIAG_LOG_FN_EXIT(f_memman_logging_id, MEMMAN_API_STATUS_OK);
    return (MEMMAN_API_STATUS_OK);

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
    SYSTEM_STATUS return_status;

    DIAG_DECLARE_FUNCTION("MEMMAN_API_Term");

    if (0 < f_memman_init_flag)
    {
        f_memman_init_flag--;
        return_status = MEMMAN_API_STATUS_OK;
    }
    else
    {
        DIAG_LOG_ERROR(f_memman_logging_id, ("Term called without init"));
        return_status = MEMMAN_API_STATUS_FAILURE;
    }

    DIAG_LOG_FN_EXIT(f_memman_logging_id, return_status);
    return (return_status);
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


