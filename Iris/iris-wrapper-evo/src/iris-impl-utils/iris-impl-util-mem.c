/*****************************************************************************
*  Copyright (c) 2022  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS-IMPL-EVO
*  Task/Module Name    : IRIS-IMPL Utils
*  File Name           : iris-impl-util-mem.c
*  Author              :
*  Originated          :
*
*  Description         : Implementation of IRIS-IMPL Mememory Manager
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
/* External dependencies */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>

#include "iris-impl-util-mem.h"
#include "iris-impl-util-log.h"
#include "systemconfig.h"
#include "systemutil_thread.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define IRIS_IMPL_LOG_ACTIVE_SEGID  g_IRIS_IMPL_logging_id

#define MHW_OFFSET_OF(field, type_struct) \
  ((ptrdiff_t) ((uint8_t *)(&(((type_struct *)NULL)->field)) - ((uint8_t *)NULL)))

/* Enable the defien if we need mem allocation list */
//#define IRIS_IMPL_UTIL_MEM_ALLOC_INFO  (1U)

#ifdef IRIS_IMPL_UTIL_MEM_ALLOC_INFO
typedef struct _IRIS_IMPL_MEM_ALLOC_LIST
{
    void *ptr;
    uint32_t size;
    struct _IRIS_IMPL_MEM_ALLOC_LIST *next;
}iris_impl_mem_alloc_list;
#endif

typedef struct _MemBlock
 {
    uint32_t size;        /* Block size:32 */
    uint8_t data[1];
 } MemBlock;

typedef struct _IRIS_IMPL_MEM_POOL
{
    uint32_t capacity;
    uint32_t current_usage_size;
    bool     is_locked;
#ifdef IRIS_IMPL_UTIL_MEM_ALLOC_INFO
    iris_impl_mem_alloc_list *allocList;
#endif
}iris_impl_mem_pool;

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
#ifdef IRIS_IMPL_UTIL_MEM_ALLOC_INFO
void iris_impl_util_mem_PrintAllocList(iris_impl_mem_alloc_list *m_node);
#endif

/* ========================================================================= */
/*                   IRIS-IMPL GLOBAL API FUNCTIONS                          */
/* ========================================================================= */

/******************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_MEM_AllocateStaticP
 *****************************************************************************/
 /*!
 *  \brief         Do memblock allocation for the given size
 *
 * \param[in]      poolHandle - Pool Handle.
 * \param[in]      Size - Allocation Size.
 * \param[out]     ptr -> to be filled
 *
 *  \return        Returns IRIS_IMPL_STATUS .
 *                      IRIS_IMPL_STATUS_OK - if Allocation succeed
 *                      IRIS_IMPL_STATUS_FAILED - if Allocation fails
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_MEM_AllocateStaticP(IRIS_IMPL_MEM_POOLHANDLE poolHandle,uint32_t Size,void **ptr)
{
    iris_impl_mem_pool *m_poolHandle = (iris_impl_mem_pool*)poolHandle;;
    MemBlock *block   = NULL;

    if((m_poolHandle != NULL) && (Size > 0))
    {
        if(m_poolHandle->capacity >= ( m_poolHandle->current_usage_size + Size) )
        {
            /* To maintain the size of the allocated pointer we have allocated block with [uint_32 size][data]
            *  This API will return [data] pointer to the caller as a allocated address.
            */
            block = (MemBlock*)malloc(Size + MHW_OFFSET_OF(data, MemBlock));

            if(block != NULL)
            {
               block->size = Size;

               *ptr = (void*)(&block->data);

               m_poolHandle->current_usage_size += Size;

            }
            else
            {
               IRIS_LOG_ERROR(("Mem allocation Failed"));
               return IRIS_IMPL_STATUS_FAILED;
            }

#ifdef IRIS_IMPL_UTIL_MEM_ALLOC_INFO

            iris_impl_mem_alloc_list *tmp;

            iris_impl_mem_alloc_list *m_node = (iris_impl_mem_alloc_list*) malloc(sizeof(iris_impl_mem_alloc_list));

            if(m_node != NULL)
            {
               m_node->ptr  = block;
               m_node->next = NULL;
               m_node->size = Size;
            }

            if(m_poolHandle->allocList == NULL)
            {
               m_poolHandle->allocList = m_node;
            }

            else
            {
               tmp = m_poolHandle->allocList;

               while(tmp->next != NULL){
                  tmp = tmp->next;
               }

               tmp->next = m_node;
            }
#endif
        }
        else
        {
            IRIS_LOG_ERROR(("Pool capacity exceeds"));
            return IRIS_IMPL_STATUS_FAILED;
        }
    }
    else
    {
        IRIS_LOG_ERROR(("Invalid Pool Handle"));
        return IRIS_IMPL_STATUS_FAILED;
    }

    return IRIS_IMPL_STATUS_OK;
}
/******************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_MEM_FreeStaticP
 *****************************************************************************/
 /*!
 *  \brief         Do memblock free for the given size
 *
 * \param[in]      poolHandle - PoolHandle.
 * \param[in]      ptr - Ptr to be Freed.
 * \param[in]      size - Ptr size to be Freed.
 *
 *  \return        Returns IRIS_IMPL_STATUS .
 *                      IRIS_IMPL_STATUS_OK - if free succeed
 *                      IRIS_IMPL_STATUS_FAILED - if free fails
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_MEM_FreeStaticP(IRIS_IMPL_MEM_POOLHANDLE poolHandle,void *ptr)
{
    iris_impl_mem_pool *m_poolHandle = (iris_impl_mem_pool*)poolHandle;;
    MemBlock *block;

    if(m_poolHandle != NULL)
    {
        if( (ptr !=NULL))
        {
            /*Get the block start address from the pointer address*/
            block = (MemBlock*)((char*)ptr - MHW_OFFSET_OF(data,MemBlock));
            m_poolHandle->current_usage_size -= block->size;
            free((void*)block);
        }
        else
        {
           IRIS_LOG_ERROR(("Invalid pinter[%p]to free",ptr));
           return IRIS_IMPL_STATUS_FAILED;
        }
    }
    else
    {
        IRIS_LOG_ERROR(("Invalid pool Handle[%p]",poolHandle));
        return IRIS_IMPL_STATUS_FAILED;
    }

    return IRIS_IMPL_STATUS_OK;
}

/******************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_MEM_Lockpool
 *****************************************************************************/
 /*!
 *  \brief
 *
 * \param[in]
 * \param[in]
 *
 *  \return        Returns IRIS_IMPL_STATUS .
 *                      IRIS_IMPL_STATUS_OK - if free succeed
 *                      IRIS_IMPL_STATUS_FAILED - if free fails
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_MEM_Lockpool(void)
{
    return IRIS_IMPL_STATUS_NOT_SUPPORTED;
}

/******************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_MEM_Lockpool
 *****************************************************************************/
 /*!
 *  \brief
 *
 * \param[in]
 * \param[in]
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if free succeed
 *                      IRIS_IMPL_STATUS_FAILED - if free fails
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_MEM_Unlockpool(void)
{
    return IRIS_IMPL_STATUS_NOT_SUPPORTED;
}

/******************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_MEM_CreatePool
 *****************************************************************************/
 /*!
 *  \brief         creates pool
 *
 * \param[in]      poolHandle - poolHandle.
 * \param[in]      poolSize - Total pool Size.
 *
 *  \return        Returns IRIS_IMPL_STATUS .
 *                      IRIS_IMPL_STATUS_OK - if pool creation succeed
 *                      IRIS_IMPL_STATUS_FAILED - if pool creation fails
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_MEM_CreatePool (IRIS_IMPL_MEM_POOLHANDLE* poolHandle,uint32_t poolSize)
{
    iris_impl_mem_pool *m_poolHandle = NULL;

    m_poolHandle = (void*) malloc(sizeof(iris_impl_mem_pool));

    if( (poolSize > 0) && (m_poolHandle != NULL))
    {
        m_poolHandle->capacity           =  poolSize;
        m_poolHandle->current_usage_size =  0;
#ifdef IRIS_IMPL_UTIL_MEM_ALLOC_INFO
        m_poolHandle->allocList          =  NULL;
#endif

        *poolHandle = (IRIS_IMPL_MEM_POOLHANDLE)m_poolHandle;
    }
    else
    {
        IRIS_LOG_ERROR(("Invalid Pool Size"));
        return IRIS_IMPL_STATUS_FAILED;
    }
    return IRIS_IMPL_STATUS_OK;
}

/******************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_MEM_DestroyPool
 *****************************************************************************/
 /*!
 *  \brief         Destroy pool
 *
 * \param[in]      poolHandle - Pool Handle.
 *
 *  \return        Returns IRIS_IMPL_STATUS .
 *                      IRIS_IMPL_STATUS_OK - if pool Destroy succeed
 *                      IRIS_IMPL_STATUS_FAILED - if pool Destroy fails
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_MEM_DestroyPool(IRIS_IMPL_MEM_POOLHANDLE poolHandle)
{
    iris_impl_mem_pool *m_poolHandle = (iris_impl_mem_pool*)poolHandle;;

    if(m_poolHandle != NULL)
    {
        if(m_poolHandle->current_usage_size !=0)
        {
            IRIS_LOG_FATAL(("Before destroying MemPool: TotalUsedSize %u != 0",
                                 m_poolHandle->current_usage_size));

            IRIS_LOG_ASSERT_EQUAL(m_poolHandle->current_usage_size, 0);
        }
        else
        {
#ifdef IRIS_IMPL_UTIL_MEM_ALLOC_INFO

            iris_impl_mem_alloc_list *tmp;

            if(m_poolHandle->allocList != NULL)
            {
               iris_impl_util_mem_PrintAllocList(m_poolHandle->allocList);

               /* Free the list*/
               while (m_poolHandle->allocList != NULL)
               {
                   tmp = m_poolHandle->allocList;
                   m_poolHandle->allocList = m_poolHandle->allocList->next;
                   free(tmp);
               }
            }
#endif
            free(m_poolHandle);
        }
    }
    return IRIS_IMPL_STATUS_OK;
}
/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

/*---------------------------------------------------------------------------*/
#ifdef IRIS_IMPL_UTIL_MEM_ALLOC_INFO
void iris_impl_util_mem_PrintAllocList(iris_impl_mem_alloc_list *m_node)
{
    iris_impl_mem_alloc_list *current_node = NULL;

    if(m_node!= NULL)
    {
        current_node = m_node;
        IRIS_LOG_INFO(("================|"));
        IRIS_LOG_INFO(("BaseAddr | Size |"));
        IRIS_LOG_INFO(("================|"));

        while ( current_node != NULL) {
            IRIS_LOG_INFO(("%#x,%d |",current_node->ptr,current_node->size));
            current_node = current_node->next;
        }

        IRIS_LOG_INFO(("================|"));
    }
    else
    {
        IRIS_LOG_INFO(("List empty\n"));
    }
}
#endif
