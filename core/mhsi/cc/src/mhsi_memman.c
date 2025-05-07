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
*  Project Name        :MHSI
*  Task/Module Name    :CC
*  File Name           :mhsi_memman.c
*  Author              :Sairam G
*  Originated          :23/08/2010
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
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_log.h"
#include "mhsi_memman.h"

/*!
 * Global Mem Pool pointer for MHSI. This pool will be used by both CC & QC.
 * Please note that this variable should not be accessed by any other source file.
 * This has been made global only to test memory leaks in MHSI during unit tests.
 */
MEMMAN_API_MemoryPoolHandle* g_mhsi_mem_pool;

/*****************************************************************************
 *  Function Name : MHSI_CreateMemPool
 *****************************************************************************/
 /*!
 *  \brief          This interface will resume the MHSI for data collection.
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre            MHSI was suspended and the New connection has been assigned
 *
 *  \post           MHSI reumes the collection
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CreateMemPool(void)
{
    SYSTEM_STATUS       memman_status;
    MHSI_INT_STATUS     return_status = MHSI_INT_STATUS_OK;
    SYSTEM_STATUS       sys_status = SYSTEMCONFIG_STATUS_OK;
    uint8_t             pool_name[MEMMAN_API_MAX_POOL_NAME_LEN];
    uint32_t            pool_name_len = (uint32_t)MEMMAN_API_MAX_POOL_NAME_LEN;
    uint32_t            pool_size;
    SYSTEMCONFIG_HANDLE config_handle;
    bool                flag = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_CreateMemPool");
    MHSI_LOG_FN_ENTRY();

    sys_status = SYSTEMCONFIG_OpenFile(
                                       MHSI_CONFIG_FILE,
                                       &config_handle);
    if (sys_status != SYSTEMCONFIG_STATUS_OK)
    {
        MHSI_LOG_FATAL(("Failed to open config file sta 0x%X", sys_status));
        return_status = MHSI_INT_STATUS_NOT_OK;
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
                MHSI_LOG_FATAL(("Failed to get config string MEMORY_POOL_NAME"));
                return_status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     MEMORY_POOL_SECTION_NAME,
                                                     MEMORY_POOL_SIZE,
                                                     &pool_size))
            {
                MHSI_LOG_FATAL(("Failed to get config integer MEMORY_POOL_SIZE"));
                return_status = MHSI_INT_STATUS_NOT_OK;
                break;
            }


            memman_status = MEMMAN_API_MemoryPoolCreateFixedSizeP(&g_mhsi_mem_pool,
                                                                   (char*)pool_name,
                                                                   NULL,
                                                                   pool_size);

            if(memman_status != MEMMAN_API_STATUS_OK)
            {
                MHSI_LOG_FATAL(("Failed to create Memory Pool status 0x%X", memman_status));
                return_status = MHSI_INT_STATUS_NOT_OK;
            }
        }while(flag);

        sys_status = SYSTEMCONFIG_CloseFile(config_handle);
    }

    MHSI_LOG_FN_EXIT(return_status);
    return (return_status);
}

/*****************************************************************************
 *  Function Name : MHSI_DestroyMemPool
 *****************************************************************************/
 /*!
 *  \brief          This interface will destroy the memory pool
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_DestroyMemPool(void)
{
    SYSTEM_STATUS       memman_status;
    MHSI_INT_STATUS     return_status = MHSI_INT_STATUS_OK;

    MHSI_DECLARE_FUNCTION("MHSI_DestroyMemPool");
    MHSI_LOG_FN_ENTRY();

    if ( NULL != g_mhsi_mem_pool )
    {
        memman_status = MEMMAN_API_MemoryPoolDestroyP(g_mhsi_mem_pool);

        if(memman_status != MEMMAN_API_STATUS_OK)
        {
            MHSI_LOG_FATAL(("Failed to destory Memory Pool status 0x%X", memman_status));
            return_status = MHSI_INT_STATUS_NOT_OK;
        }
        else
        {
            g_mhsi_mem_pool = NULL;
        }
    }

    MHSI_LOG_FN_EXIT(return_status);
    return (return_status);
}


/******************************************************************************
*  Function Name : MHSI_CC_MallocCallback
*****************************************************************************/
/*!
*  \brief          Alloc function callback for context creation
*
*  \param[in]      size - memory size requested
*
*  \return         returns the pointer to the memory block.
*
*****************************************************************************/
void *MHSI_MallocCallback(uint32_t size)
{
    void* ptr;

    MHSI_DECLARE_FUNCTION("MHSI_MallocCallback");
    MHSI_LOG_FN_ENTRY();

    ptr = MHSI_MemMalloc(size);

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
    return (ptr);
}


/******************************************************************************
*  Function Name : MHSI_CC_FreeCallback
*****************************************************************************/
/*!
*  \brief          free function callback for context creation
*
*  \param[in]      ptr - memory pointer to be freed
*
*  \return         MHSI_INT_STATUS_OK - SUCCESS
*
*****************************************************************************/
SYSTEM_STATUS MHSI_FreeCallback(void *ptr)
{
    MHSI_DECLARE_FUNCTION("MHSI_FreeCallback");
    MHSI_LOG_FN_ENTRY();

    MHSI_MemFree(ptr);

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
    return (MHSI_INT_STATUS_OK);
}


/******************************************************************************
*  Function Name : MHSI_MemMalloc
*****************************************************************************/
/*!
*  \brief          alloc function
*
*  \param[in]      size - memory size requested
*
*  \return         returns the pointer to the memory block.
*
*****************************************************************************/
void* MHSI_MemMalloc_DBG(uint32_t size, char *file, int line)
{
/*lint -e(550)*/
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    void *ptr;

    MHSI_DECLARE_FUNCTION("MHSI_MemMalloc_DBG");
    MHSI_LOG_FN_ENTRY();

    ptr = MEMMAN_API_AllocStaticP(g_mhsi_mem_pool,size);
    if(NULL == ptr)
    {
        status = MHSI_INT_STATUS_NOT_OK;
        MHSI_LOG_FATAL(("MEMMAN_API_AllocStaticP Failed"));
    }
#if 1
    else
    {
        MHSI_LOG_INFO1(("Allocated %d bytes to 0x%x at %s, %d ", size,ptr,file,line));
    }
#endif
    MHSI_LOG_FN_EXIT(status);
    return (void *)ptr;
/*lint -save -e(550)*/
}


/******************************************************************************
*  Function Name : MHSI_MemMalloc
*****************************************************************************/
/*!
*  \brief          alloc function
*
*  \param[in]      size - memory size requested
*
*  \return         returns the pointer to the memory block.
*
*****************************************************************************/
void* MHSI_MemReAlloc_DBG(void *ptr, uint32_t size, char *file, int line)
{
/*lint -e(550)*/
    void *old_ptr = NULL;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_DECLARE_FUNCTION("MHSI_MemReAlloc_DBG");
    MHSI_LOG_FN_ENTRY();

    old_ptr = ptr;

    ptr = MEMMAN_API_ReallocStaticP(g_mhsi_mem_pool,ptr,size);
    if(NULL == ptr)
    {
        status = MHSI_INT_STATUS_NOT_OK;
        MHSI_LOG_FATAL(("MEMMAN_API_ReallocStaticP Failed"));
    }
#if 1
    else
    {
        MHSI_LOG_INFO1(("Freed ptr 0x%x at %s, %d", old_ptr,file,line));
        MHSI_LOG_INFO1(("Allocated %d bytes to 0x%x at %s, %d ", size,ptr,file,line));
    }
#endif
    MHSI_LOG_FN_EXIT(status);
    return ptr;
/*lint -save -e(550)*/
}



/******************************************************************************
*  Function Name : MHSI_MemFree
*****************************************************************************/
/*!
*  \brief          free function
*
*  \param[in]      ptr - pointer to the memory
*
*  \return         None.
*
*****************************************************************************/
void MHSI_MemFree_DBG(void *ptr, char * file, int line)
{
/*lint -e(550)*/
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    SYSTEM_STATUS sys_status;

    MHSI_DECLARE_FUNCTION("MHSI_MemFree_DBG");
    MHSI_LOG_FN_ENTRY();

    if(NULL != ptr)
    {
        sys_status = MEMMAN_API_FreeStaticP(g_mhsi_mem_pool,ptr);
        if ( MEMMAN_API_STATUS_OK != sys_status )
        {
            status = MHSI_INT_STATUS_NOT_OK;
            MHSI_LOG_FATAL(("MEMMAN_API_FreeStaticP Failed"));
            MHSI_LOG_ERROR(("FAILED Free ptr 0x%x at %s, %d", ptr,file,line));
        }
#if 1
        else
        {
            MHSI_LOG_INFO1(("Freed ptr 0x%x at %s, %d", ptr,file,line));
        }
#endif
    }

    MHSI_LOG_FN_EXIT(status);
/*lint -save -e(550)*/
}

