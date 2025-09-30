/*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:    This file contains the functionality necessary to support
                    --------------   FILL IT IN  ----------.

 */

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e553 */
/* Includes */
#include "string.h"
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"

#include "apitype.h"
#include "api_upnp.h"
#include "apixdbg.h"
#include "apisienq.h"

#include "coredbg.h"
#include "tv_core.h"

#include "system_common.h"
#include "systemconfig_common.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "system_common.h"
#include "memman.h"
#include "memman_api.h"
#include "systemalarm.h"
#include "systemconfig.h"

#include "umr_mem.h"

static MEMMAN_API_MemoryPoolHandle     *g_umr_pool_handle;

/******************************************************************************
 *  Function Name : UMR_MEM_POOL_Create
 *****************************************************************************/
 /*!
 *  \brief        : create mem pool
 *
 *  \param[in]    : void
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS UMR_MEM_POOL_Create (void)
{
    SYSTEMCONFIG_HANDLE           cfg_handle          = SYSTEMCONFIG_HANDLE_INVALID;
    SYSTEM_STATUS                 ret_system_status   = SYSTEM_STATUS_OK;
    SYSTEM_STATUS                 ret_status          = SYSTEM_STATUS_OK;
    ULONG                         umr_pool_size;
    ULONG                         string_length;
    UBYTE                         mempool_name_buffer[UMR_MAX_CONFIG_LENGTH];

    do
    {
        ret_system_status = SYSTEMCONFIG_OpenFile(UMR_CONFIG_FILE, &cfg_handle);
        if ((SYSTEMCONFIG_STATUS_OK != ret_system_status) || (SYSTEMCONFIG_HANDLE_INVALID == cfg_handle))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_MEM_POOL_Create", \
                   "SYSTEMCONFIG_OpenFile() failed with status = 0x%X", ret_system_status));
            ret_status = SYSTEM_STATUS_NOT_OK;
            break;
        }

        ret_system_status = SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                                UMR_SECTION_MEMPOOL,
                                UMR_POOL_SIZE,
                                (uint32_t *)&umr_pool_size);
        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_MEM_POOL_Create", \
                   "UMR config read pool size failed with status = 0x%X", ret_system_status));
            ret_status = SYSTEM_STATUS_NOT_OK;
            break;
        }

        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_MEM_POOL_Create", "UMR_POOL_SIZE return status 0x%X size %lu",ret_system_status,umr_pool_size));

        string_length = UMR_MAX_CONFIG_LENGTH;
        ret_system_status = SYSTEMCONFIG_GetStringValue(cfg_handle,
                                UMR_SECTION_MEMPOOL,
                                UMR_POOL_NAME,
                                (uint32_t *)&string_length,
                                (char *)&mempool_name_buffer[0]);
        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_MEM_POOL_Create", \
                   "UMR read pool name from Config File failed with status = 0x%X", ret_system_status));
            ret_status = SYSTEM_STATUS_NOT_OK;
            break;
        }
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_MEM_POOL_Create",
                "UMR_POOL_NAME ret_status 0x%X name %s",ret_system_status,mempool_name_buffer));

        ret_system_status = MEMMAN_API_MemoryPoolCreateFixedSizeP(
                                &g_umr_pool_handle,
                                (char *)&mempool_name_buffer[0],
                                NULL,
                                umr_pool_size);
        if ((MEMMAN_API_STATUS_OK != ret_system_status) || (NULL == g_umr_pool_handle))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_MEM_POOL_Create", \
                   "MEMMAN_API_MemoryPoolCreateFixedSizeP() failed with status = 0x%X", ret_system_status));
            ret_status = SYSTEM_STATUS_NOT_OK;
            break;
        }

        /*If we reached here , it means all previous steps were successful*/
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_MEM_POOL_Create", "Have sucessfully created mem pool"));
        ret_status = SYSTEM_STATUS_OK;

    }
    while(FALSE);

    if(SYSTEMCONFIG_HANDLE_INVALID != cfg_handle)
    {
        ret_system_status = SYSTEMCONFIG_CloseFile(cfg_handle);
        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_MEM_POOL_Create", \
                   "SYSTEMCONFIG_CloseFile() failed with status = 0x%X", ret_system_status));
            ret_status = SYSTEM_STATUS_NOT_OK;
        }
    }

    return (ret_status);
}

/******************************************************************************
 *  Function Name : UMR_MEM_POOL_AllocateMemory
 *****************************************************************************/
 /*!
 *  \brief        : Allocate mem pool
 *
 *  \param[in]    : size_to_allocate
 *  \param[out]    : umr_alloc_ptr pointer to pool
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/

void* UMR_MEM_POOL_AllocateMemory(
                                uint32_t  size_to_allocate)
{
    return MEMMAN_API_AllocStaticP(
                                    g_umr_pool_handle,
                                    size_to_allocate);
}


/******************************************************************************
 *  Function Name : UMR_MEM_POOL_FreeMemory
 *****************************************************************************/
 /*!
 *  \brief        : Free memory pool
 *
 *  \param[in]    : umr_alloc_ptr
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
SYSTEM_STATUS UMR_MEM_POOL_FreeMemory (void * umr_alloc_ptr)
{
    SYSTEM_STATUS          ret_status = SYSTEM_STATUS_NOT_OK;

    do
    {
        if (NULL == g_umr_pool_handle)
        {
            ret_status = SYSTEM_STATUS_NOT_OK;
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_MEM_POOL_FreeMemory", \
                            "umr pool handle failed umr_alloc_handle:NULL"));
            break;
        }

        ret_status = MEMMAN_API_FreeStaticP(
                                g_umr_pool_handle,
                                umr_alloc_ptr);

        if(MEMMAN_API_STATUS_OK != ret_status)
        {
            ret_status = SYSTEM_STATUS_NOT_OK;
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_MEM_POOL_FreeMemory", \
                            "MEMMAN_API_FreeStaticP() failed with status = 0x%X", ret_status));
        }

    } while(FALSE);

    return (ret_status);
}

/******************************************************************************
 *  Function Name : UMR_MEM_POOL_CtxAllocMem
 *****************************************************************************/
 /*!
 *  \brief        : Needed by SYSTEMUTIL_CTX
 *
 *  \param[in]    : size
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
void* UMR_MEM_POOL_CtxAllocMem(ULONG size)
{
    return UMR_MEM_POOL_AllocateMemory(size);
}


/******************************************************************************
 *  Function Name : UMR_MEM_POOL_CtxFreeMem
 *****************************************************************************/
 /*!
 *  \brief        : Needed by SYSTEMUTIL_CTX
 *
 *  \param[in]    : ptBuffer
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
SYSTEM_STATUS UMR_MEM_POOL_CtxFreeMem(void *ptBuffer)
{
    SYSTEM_STATUS ret_status = SYSTEM_STATUS_OK;

    /* To Avoid PC Lint Warning */
    ptBuffer = ptBuffer;

    ret_status = UMR_MEM_POOL_FreeMemory(ptBuffer);

    return ret_status;
}

/******************************************************************************
 *  Function Name : UMR_MEM_POOL_Destroy
 *****************************************************************************/
 /*!
 *  \brief        : Destroy mem pool
 *
 *  \param[in]    : void
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
SYSTEM_STATUS UMR_MEM_POOL_Destroy (void)
{
    SYSTEM_STATUS      ret_status = SYSTEM_STATUS_OK;

    ret_status = MEMMAN_API_MemoryPoolDestroyP(g_umr_pool_handle);
    if (MEMMAN_API_STATUS_OK != ret_status)
    {
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task_Destroy", \
               "MEMMAN_API_MemoryPoolDestroyP() failed with status = 0x%X", ret_status));
        ret_status = SYSTEM_STATUS_NOT_OK;
    }

    return (ret_status);
}

