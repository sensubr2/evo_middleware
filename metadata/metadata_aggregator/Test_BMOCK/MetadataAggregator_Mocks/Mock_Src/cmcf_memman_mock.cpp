
#include "stdafx.h"

/* ANSI includes */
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
//#include "ucos.h"

/* API includes */
#include "apitype.h"
extern "C" {
#include "api_cmm.h"
//};

/* Intermodule includes */
#include "system_common.h"
#include "memman_common.h"
#include "memman_api.h"
#include "mem_defs.h"
#include "memman.h"
#include "systemutil_thread.h"
#include "diag_log.h"

//extern "C" {
#include "cmcf_heap.h"
};

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e553 */

/*CQ 1280947 - Global mutex for acessing MEMMAN data structures */
extern "C" SYSTEMUTIL_THR_Mutex_t memman_mutex;

/* Component id for debug logs */
uint8_t f_memman_logging_id;

/* Keeps count on no. of initialisations that were done */
static uint8_t f_memman_user_cnt = 0U;

static MEMPOOL_NODE  MemManArray[MEMMAN_API_NB_POOL_MAX];
static MEMPOOL_NODE* pool_list_head = (MEMPOOL_NODE *) NULL;
static MEMPOOL_NODE* pool_list_end = (MEMPOOL_NODE *) NULL;
static uint8_t       f_poolRegCount = 0U;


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

        DIAG_LOG_FN_EXIT(f_memman_logging_id, status);

    }while(loop_ctrl_flag);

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
    DIAG_LOG_FN_EXIT(f_memman_logging_id, 0);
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
    self->top = (LINKABLE *)linkable;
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
    static int int_temp = 0;
    /* CQ 1280947 */
    (void)MEMMAN_InitDiag();

    DIAG_LOG_FN_ENTRY(f_memman_logging_id);
    
    if(!int_temp)
    {
        (void)SYSTEMUTIL_THR_MutexInit(&memman_mutex, NULL, NULL);
        int_temp = 1;
    }

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&memman_mutex))
    {
        DIAG_LOG_ERROR(f_memman_logging_id,("SYSTEMUTIL_THR_MutexLock failed !!!\n"));
    }
    else
    {
        if(f_memman_user_cnt == 0u)
        {
            InitMemoryNodes();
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

    DIAG_LOG_FN_EXIT(f_memman_logging_id, 0);

    return mem_size;
}


/***************************************************************************************************************
 *
 *  Function Name : MEMMAN_API_MemoryPoolCreateFixedSizeP
 *
 *  Description   : Create a memory pool which will be used for memory management
 *                  for a particual client module. This call can either work with
 *                  a pre-allocated block of memory (if baseAddr given) or allocate
 *                  a block of memory using APIPseudoMalloc(). This Memory block
 *                  is then used to create a partition, which will then be supplied
 *                  to the Heap implementation as a contiguos block of memory for
 *                  management.
 *
 *                  **NOTE**:Incase we need to allocate memory, then HEAPSIZE defined
 *                          in cmm_int.h needs to be modified accordingly as per the
 *                          requirements.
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
 ***************************************************************************************************************/
SYSTEM_STATUS  MEMMAN_API_MemoryPoolCreateFixedSizeP(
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

    MOCK(4, (IGN(pool),IN_PTR(name),IN(baseAddr),IN(maxSize)));

    DIAG_DECLARE_FUNCTION(" MEMMAN_API_MemoryPoolCreateFixedSizeP");

    memset(&poolHandleNode, 0 , sizeof(poolHandleNode));

    /* CQ 1280947 */
    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&memman_mutex))
    {
        DIAG_LOG_ERROR(f_memman_logging_id,("SYSTEMUTIL_THR_MutexLock failed !!!\n"));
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
                //*pool = NULL;
                status = MEMMAN_API_STATUS_POOL_EXISTS;
                DIAG_LOG_ERROR(f_memman_logging_id,
                             ("Pool with name %s already exist", poolHandle->name));

                break;
            }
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
                poolHandleNode.malloc_memory = APIPseudoMalloc(maxSize);

                if (NULL == poolHandleNode.malloc_memory)
                {
                    status = MEMMAN_API_STATUS_NO_MORE_MEMORY;
                    DIAG_LOG_ERROR(f_memman_logging_id,
                                 ("APIPseudoMalloc failed !!!"));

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
                    APIPseudoFree(poolHandleNode.malloc_memory);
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
                    APIPseudoFree(poolHandleNode.malloc_memory);
                }
                break;
            }

            status = MEMMAN_API_STATUS_OK;
            DIAG_LOG_INFO(f_memman_logging_id, ("name = %s, pool = 0x%x\n",
                                                (char *)poolHandleNode.name,
                                                *pool));

            DIAG_LOG_FN_EXIT(f_memman_logging_id, status);

        }while(loop_ctrl_flag);

        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock(&memman_mutex))
        {
            DIAG_LOG_WARN(f_memman_logging_id,("SYSTEMUTIL_THR_MutexUnlock failed !!!\n"));
        }
    }

    DIAG_LOG_FN_EXIT(f_memman_logging_id, status);
    return (status);
}


void* MEMMAN_API_AllocStaticP(
                            MEMMAN_API_MemoryPoolHandle *pool,
                            uint32_t size )
{
    void* result = NULL;

    MOCK(2,(IN_PTR(pool),IN(size)));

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
    DIAG_LOG_FN_EXIT(f_memman_logging_id, 0);

    return result;
}


void* MEMMAN_API_ReallocStaticP(
                               MEMMAN_API_MemoryPoolHandle *pool,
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

    MOCK(2,(IN_PTR(pool),IN_PTR(ptr)));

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

    DIAG_LOG_FN_EXIT(f_memman_logging_id, 0);

    return status;

}


SYSTEM_STATUS MEMMAN_API_MemoryPoolDestroyP(
                        MEMMAN_API_MemoryPoolHandle *pool)
{
    SYSTEM_STATUS status = MEMMAN_API_STATUS_FAILURE;
    bool loop_ctrl_flag = false; /* Do Not Alter the value */
    HEAP_STATUS mem_mgr_status = HEAP_STATUS_FAILED;

    MOCK(1,(IN_PTR(pool)));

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
                APIPseudoFree(pool->malloc_memory);
            }

            /* CQ 1280947 */
            mem_mgr_status = HEAP_Destroy_Partition(pool->mem_pool_handle);
            status = MapHeapStatusToMemman(mem_mgr_status);

            DIAG_LOG_FN_EXIT(f_memman_logging_id, status);

        }while(loop_ctrl_flag);

        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock(&memman_mutex))
        {
            DIAG_LOG_WARN(f_memman_logging_id,("SYSTEMUTIL_THR_MutexUnlock failed !!!\n"));
        }
    }

    DIAG_LOG_FN_EXIT(f_memman_logging_id, 0);
    return (status);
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

    DIAG_LOG_FN_EXIT(f_memman_logging_id, 0);
    return (ptr);
}


