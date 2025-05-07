/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :MHC SDLM Client
*  Task/Module Name    :MHC SDLM CLient MEMORY MANAGER
*  File Name           :sdlm_memman.c
*  Author              :Shiv Kedia
*  Originated          :27/08/2016
*
*  Description         :This file contains all the interfaces related to the
*                       memory pool
*
******************************************************************************/
/* CMCF Inc */
#include "memman.h"
#include "memman_api.h"
#include "system_common.h"
#include "systemconfig.h"
#include "systemitc_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "diag_log.h"
#include "systemstring.h"

/* Inter Module */
#include "sdlm_internal.h"
#include "sdlm_cfg.h"
#include "sdlm_log.h"
#include "sdlm_memman.h"

/*!
 * Global Mem Pool pointer for SDLM. This pool will be used by both CC & QC.
 * Please note that this variable should not be accessed by any other source file.
 * This has been made global only to test memory leaks in SDLM during unit tests.
 */
MEMMAN_API_MemoryPoolHandle* g_sdlm_mem_pool;

/*****************************************************************************
 *  Function Name : SDLM_CreateMemPool
 *****************************************************************************/
 /*!
 *  \brief          This interface will resume the SDLM for data collection.
 *
 *  \return         Returns the status of the request as SDLM_INT_STATUS.
 *                  possible values are
 *                  SDLM_INT_STATUS_OK - Request executed successfully.
 *                  SDLM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre            SDLM was suspended and the New connection has been assigned
 *
 *  \post           SDLM reumes the collection
 *
 *****************************************************************************/
SDLM_INT_STATUS SDLM_CreateMemPool(void)
{
    SYSTEM_STATUS       memman_status;
    SDLM_INT_STATUS     return_status = SDLM_INT_STATUS_OK;
    SYSTEM_STATUS       sys_status = SYSTEMCONFIG_STATUS_OK;
    uint8_t             pool_name[MEMMAN_API_MAX_POOL_NAME_LEN];
    uint32_t            pool_name_len = (uint32_t)MEMMAN_API_MAX_POOL_NAME_LEN;
    uint32_t            pool_size;
    SYSTEMCONFIG_HANDLE config_handle;
    bool                flag = false;

    SDLM_DECLARE_FUNCTION("SDLM_CC_CreateMemPool");
    SDLM_LOG_FN_ENTRY();

    sys_status = SYSTEMCONFIG_OpenFile(
                                       SDLM_CONFIG_FILE,
                                       &config_handle);
    if (sys_status != SYSTEMCONFIG_STATUS_OK)
    {
        SDLM_LOG_FATAL(("Failed to open config file sta 0x%X", sys_status));
        return_status = SDLM_INT_STATUS_NOT_OK;
    }
    else
    {
        do
        {
            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetStringValue(config_handle,
                                                    MEMORY_POOL_SECTION_NAME,
                                                    MEMORY_POOL_NAME,
                                                    &pool_name_len,
                                                    (char*)pool_name))
            {
                SDLM_LOG_FATAL(("Failed to get config string MEMORY_POOL_NAME"));
                return_status = SDLM_INT_STATUS_NOT_OK;
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     MEMORY_POOL_SECTION_NAME,
                                                     MEMORY_POOL_SIZE,
                                                     &pool_size))
            {
                SDLM_LOG_FATAL(("Failed to get config integer MEMORY_POOL_SIZE"));
                return_status = SDLM_INT_STATUS_NOT_OK;
                break;
            }

            memman_status = MEMMAN_API_MemoryPoolCreateFixedSizeP(&g_sdlm_mem_pool,
                                                                   (char*)pool_name,
                                                                   NULL,
                                                                   pool_size);

            if(memman_status != MEMMAN_API_STATUS_OK)
            {
                SDLM_LOG_FATAL(("Failed to create Memory Pool status 0x%X", memman_status));
                return_status = SDLM_INT_STATUS_NOT_OK;
            }
        }while(flag);

        sys_status = SYSTEMCONFIG_CloseFile(config_handle);
    }

    SDLM_LOG_FN_EXIT(return_status);
    return (return_status);
}

/*****************************************************************************
 *  Function Name : SDLM_DestroyMemPool
 *****************************************************************************/
 /*!
 *  \brief          This interface will destroy the memory pool
 *
 *  \return         Returns the status of the request as SDLM_INT_STATUS.
 *                  possible values are
 *                  SDLM_INT_STATUS_OK - Request executed successfully.
 *                  SDLM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
SDLM_INT_STATUS SDLM_DestroyMemPool(void)
{
    SYSTEM_STATUS       memman_status;
    SDLM_INT_STATUS     return_status = SDLM_INT_STATUS_OK;

    SDLM_DECLARE_FUNCTION("SDLM_DestroyMemPool");
    SDLM_LOG_FN_ENTRY();

    if ( NULL != g_sdlm_mem_pool )
    {
        memman_status = MEMMAN_API_MemoryPoolDestroyP(g_sdlm_mem_pool);

        if(memman_status != MEMMAN_API_STATUS_OK)
        {
            SDLM_LOG_FATAL(("Failed to destory Memory Pool status 0x%X", memman_status));
            return_status = SDLM_INT_STATUS_NOT_OK;
        }
        else
        {
            g_sdlm_mem_pool = NULL;
        }
    }

    SDLM_LOG_FN_EXIT(return_status);
    return (return_status);
}


/******************************************************************************
*  Function Name : SDLM_CC_MallocCallback
*****************************************************************************/
/*!
*  \brief          Alloc function callback for context creation
*
*  \param[in]      size - memory size requested
*
*  \return         returns the pointer to the memory block.
*
*****************************************************************************/
void *SDLM_MallocCallback(uint32_t size)
{
    void* ptr = NULL;

    SDLM_DECLARE_FUNCTION("SDLM_MallocCallback");
    SDLM_LOG_FN_ENTRY();

    ptr = SDLM_MemMalloc(size);

    SDLM_LOG_FN_EXIT(SDLM_INT_STATUS_OK);
    return (ptr);
}


/******************************************************************************
*  Function Name : SDLM_CC_FreeCallback
*****************************************************************************/
/*!
*  \brief          free function callback for context creation
*
*  \param[in]      ptr - memory pointer to be freed
*
*  \return         SDLM_INT_STATUS_OK - SUCCESS
*
*****************************************************************************/
SYSTEM_STATUS SDLM_FreeCallback(void *ptr)
{
    SDLM_DECLARE_FUNCTION("SDLM_FreeCallback");
    SDLM_LOG_FN_ENTRY();

    SDLM_MemFree(ptr);

    SDLM_LOG_FN_EXIT(SDLM_INT_STATUS_OK);
    return (SDLM_INT_STATUS_OK);
}


/******************************************************************************
*  Function Name : SDLM_MemMalloc
*****************************************************************************/
/*!
*  \brief          alloc function
*
*  \param[in]      size - memory size requested
*
*  \return         returns the pointer to the memory block.
*
*****************************************************************************/
void* SDLM_MemMalloc_DBG(uint32_t size, char *file, int line)
{
/*lint -e(550)*/
    SDLM_INT_STATUS status = SDLM_INT_STATUS_OK;
    void            *ptr   = NULL;

    SDLM_DECLARE_FUNCTION("SDLM_MemMalloc_DBG");
    SDLM_LOG_FN_ENTRY();

    ptr = MEMMAN_API_AllocStaticP(g_sdlm_mem_pool,size);
    if (NULL == ptr)
    {
        status = SDLM_INT_STATUS_NOT_OK;
        SDLM_LOG_FATAL(("MEMMAN_API_AllocStaticP Failed size %d", size));
    }
    else
    {
        SDLM_LOG_MEM_INFO(("Allocated %d bytes to 0x%x at %s, %d ", size,ptr,file,line));
    }

    SDLM_LOG_FN_EXIT(status);
    return (void *)ptr;
/*lint -save -e(550)*/
}


/******************************************************************************
*  Function Name : SDLM_MemMalloc
*****************************************************************************/
/*!
*  \brief          alloc function
*
*  \param[in]      size - memory size requested
*
*  \return         returns the pointer to the memory block.
*
*****************************************************************************/
void* SDLM_MemReAlloc_DBG(void *ptr, uint32_t size, char *file, int line)
{
/*lint -e(550)*/
    void *old_ptr = NULL;
    SDLM_INT_STATUS status = SDLM_INT_STATUS_OK;

    SDLM_DECLARE_FUNCTION("SDLM_MemReAlloc_DBG");
    SDLM_LOG_FN_ENTRY();

    old_ptr = ptr;

    ptr = MEMMAN_API_ReallocStaticP(g_sdlm_mem_pool,ptr,size);
    if(NULL == ptr)
    {
        status = SDLM_INT_STATUS_NOT_OK;
        SDLM_LOG_FATAL(("MEMMAN_API_ReallocStaticP Failed"));
    }
    else
    {
        SDLM_LOG_MEM_INFO(("Freed ptr 0x%x at %s, %d", old_ptr,file,line));
        SDLM_LOG_MEM_INFO(("Allocated %d bytes to 0x%x at %s, %d ", size,ptr,file,line));
    }
    SDLM_LOG_FN_EXIT(status);
    return ptr;
/*lint -save -e(550)*/
}



/******************************************************************************
*  Function Name : SDLM_MemFree
*****************************************************************************/
/*!
*  \brief          free function
*
*  \param[in]      ptr - pointer to the memory
*
*  \return         None.
*
*****************************************************************************/
void SDLM_MemFree_DBG(void *ptr, char * file, int line)
{
/*lint -e(550)*/
    SDLM_INT_STATUS status = SDLM_INT_STATUS_OK;
    SYSTEM_STATUS sys_status;

    SDLM_DECLARE_FUNCTION("SDLM_MemFree_DBG");
    SDLM_LOG_FN_ENTRY();

    if(NULL != ptr)
    {
        sys_status = MEMMAN_API_FreeStaticP(g_sdlm_mem_pool,ptr);
        if ( MEMMAN_API_STATUS_OK != sys_status )
        {
            status = SDLM_INT_STATUS_NOT_OK;
            SDLM_LOG_FATAL(("MEMMAN_API_FreeStaticP Failed"));
            SDLM_LOG_ERROR(("FAILED Free ptr 0x%x at %s, %d", ptr,file,line));
        }
        else
        {
            SDLM_LOG_MEM_INFO(("Freed ptr 0x%x at %s, %d", ptr,file,line));
        }
    }
    else
    {
        status = SDLM_INT_STATUS_NOT_OK;
        SDLM_LOG_FATAL(("SDLM_MemFree_DBG Failed"));
    }

    SDLM_LOG_FN_EXIT(status);
/*lint -save -e(550)*/
}

