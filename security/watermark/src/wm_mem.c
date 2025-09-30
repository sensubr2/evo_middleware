/******************************************************************************
*                    Copyright (c) Synamedia Limited 2019                     *
*                                                                             *
*             P R O P R I E T A R Y & C O N F I D E N T I A L                 *
*******************************************************************************
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*******************************************************************************
*                                                                             *
*  Project Name        :  Watermark                                           *
*  Task/Module Name    :  Watermark memory functionality                      *
*  File Name           :  wm_mem.c                                            *
*  Description         :  API interface for watermark memory                  *
*  Author              :  dchellam                                            *
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#include <stdint.h>

#include "ucos.h"

#include "apitype.h"
#include "api_cmm.h"

#include "wm_api.h"
#include "wm_log.h"
#include "wm_mem.h"

/*******************************************************************************
* defines
*******************************************************************************/
#ifndef WATERMARK_MEM_POOL_SIZE
#define WM_MAX_MEMORY           (512 *1024)
#else
#define WM_MAX_MEMORY           (WATERMARK_MEM_POOL_SIZE * 1024)
#endif /*WATERMARK_MEM_POOL_SIZE*/

/*******************************************************************************
* typedefs
*******************************************************************************/

/*******************************************************************************
 * Global declaration
 *******************************************************************************/

/*******************************************************************************
 * Extern declaration
 *******************************************************************************/

/*******************************************************************************
*  Static declaration
*******************************************************************************/
static  PARTITION_TAG   wm_mem_partition_tag               = NULL;
static  uint8_t         wm_mem_pool_base[WM_MAX_MEMORY]    = {0};

/*******************************************************************************
*  Static function declaration
*******************************************************************************/

/*******************************************************************************
*  Static definition
*******************************************************************************/

/******************************************************************************
*  Function Name : WmMem_CreatePartition
*  Description   : Create partition from local array pool for allocation
*                   and deallocation operation
*  Parameters    : None
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmMem_CreatePartition (void)
{
    WM_STATUS   ret_status  = WM_STATUS_FAILED;
    STATUS      core_status = NOT_OK;

    WM_DECLARE_FUNCTION("WmMem_CreatePartition");
    WM_LOG_FN_ENTRY();

    if(NULL == wm_mem_partition_tag)
    {
        core_status = APIPartitionRequest(&wm_mem_partition_tag, WM_MAX_MEMORY, wm_mem_pool_base);

        if(OK != core_status)
        {
            WM_LOG_FATAL(("WmMem_CreatePartition : APIPartitionRequest Failed Size[0x%X] core_status[0x%X]",
                WM_MAX_MEMORY, core_status));
        }
        else
        {
            WM_LOG_INFO1(("WmMem_CreatePartition : APIPartitionRequest Success size[%u] Tag[0x%X] Array[0x%X]",
                WM_MAX_MEMORY,
                wm_mem_partition_tag,
                wm_mem_pool_base ));
        }
    }
    else
    {
        // Already partition is created.
        core_status = OK;
        WM_LOG_INFO1(("WmMem_CreatePartition : Partition Already Created size[%u] Tag[0x%X] Array[0x%X]",
            WM_MAX_MEMORY,
            wm_mem_partition_tag,
            wm_mem_pool_base ));
    }

    ret_status = ((core_status == OK)? WM_STATUS_SUCCESS: WM_STATUS_FAILED);

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/******************************************************************************
*  Function Name : WmMem_AllocateMem
*  Description   : Allocate memory from the watermark partition
*  Parameters    : size to allocate
*  Returns       : allocated memory pointer
******************************************************************************/
void* WmMem_AllocateMem (uint32_t size)
{
    void *ret_mem_ptr = NULL;

    WM_DECLARE_FUNCTION("WmMem_AllocateMem");
    WM_LOG_FN_ENTRY();

    if((NULL != wm_mem_partition_tag) && (0 != size))
    {
        ret_mem_ptr = APIPseudoMallocInPartition(wm_mem_partition_tag,size);

        if(NULL == ret_mem_ptr)
        {
            WM_LOG_FATAL(("WmMem_AllocateMem : APIPseudoMallocInPartition Failed Size[0x%X]",
                size));
        }
        else
        {
            WM_LOG_INFO2(("WmMem_AllocateMem : APIPseudoMallocInPartition Success PartitionTag[0x%X] size[%u] ret_mem_ptr[0x%X]",
                wm_mem_partition_tag, size, ret_mem_ptr ));
        }
    }
    else
    {
        WM_LOG_ERROR(("WmMem_AllocateMem : Invalid Param PartitionTag[0x%X] Size[0x%X]",
            wm_mem_partition_tag, size));
    }

    WM_LOG_FN_EXIT(ret_mem_ptr);
    return ret_mem_ptr;
}

/******************************************************************************
*  Function Name : WmMem_DeallocateMem
*  Description   : Deallocate memory to the watermark partition
*  Parameters    : mem_ptr allocated memory pointer
*  Returns       : None
******************************************************************************/
void WmMem_DeallocateMem (void *mem_ptr)
{
    WM_DECLARE_FUNCTION("WmMem_DeallocateMem");
    WM_LOG_FN_ENTRY();

    if((NULL != wm_mem_partition_tag) && (NULL != mem_ptr))
    {
        APIPseudoFreeInPartition(wm_mem_partition_tag,mem_ptr);
        WM_LOG_INFO2(("WmMem_DeallocateMem : APIPseudoFreeInPartition PartitionTag[0x%X] mem_ptr[0x%X]",
                wm_mem_partition_tag,mem_ptr ));
    }
    else
    {
        WM_LOG_ERROR(("WmMem_DeallocateMem : Invalid Arg PartitionTag[0x%X] mem_ptr[0x%X]",
            wm_mem_partition_tag, mem_ptr));
    }

    WM_LOG_FN_EXIT(WM_STATUS_SUCCESS);
}

/******************************************************************************
*  Function Name : WmMem_GetStats
*  Description   : Get statistics of memory
*  Parameters    : unfrag_memory and total_free_memory to be filled
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmMem_GetStats (uint32_t *unfrag_memory, uint32_t *total_free_memory)
{
    WM_STATUS           ret_status      = WM_STATUS_FAILED;
    STATUS              core_status     = NOT_OK;
    CMM_STATS           cmm_stats       = { 0 };

    WM_DECLARE_FUNCTION("WmMem_GetStats");
    WM_LOG_FN_ENTRY();

    if(NULL != wm_mem_partition_tag)
    {
        core_status = APIMemoryGetStatsInPartition(wm_mem_partition_tag, &cmm_stats);
        WM_LOG_INFO1(("WmMem_GetStats : APIMemoryGetStatsInPartition Tag[0x%X] total_free_memory[0x%X] unfrag_memory[0x%X] core_status[0x%X]",
            wm_mem_partition_tag,
            cmm_stats.total_free_memory,
            cmm_stats.unfrag_memory,
            core_status ));
    }
    else
    {
        WM_LOG_ERROR(("WmMem_GetStats : Partition Not yet created Tag[0x%X] total_free_memory[0x%X] unfrag_memory[0x%X] core_status[0x%X]",
            wm_mem_partition_tag,
            total_free_memory,
            unfrag_memory,
            core_status ));
    }

    if(NULL != unfrag_memory)
    {
        *unfrag_memory = (uint32_t)cmm_stats.unfrag_memory;
    }

    if(NULL != total_free_memory)
    {
        *total_free_memory = (uint32_t)cmm_stats.total_free_memory;
    }

    ret_status = ((core_status == OK)? WM_STATUS_SUCCESS: WM_STATUS_FAILED);

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/******************************************************************************
*  Function Name : WmMem_ReleasePartition
*  Description   : Release the partition
*  Parameters    : None
*  Returns       : WM_STATUS
******************************************************************************/
WM_STATUS WmMem_ReleasePartition (void)
{
    WM_STATUS       ret_status      = WM_STATUS_FAILED;
    STATUS          core_status     = NOT_OK;

    WM_DECLARE_FUNCTION("WmMem_ReleasePartition");
    WM_LOG_FN_ENTRY();

    if(NULL != wm_mem_partition_tag)
    {
        core_status = APIPartitionRelease(wm_mem_partition_tag);

        if(OK != core_status)
        {
            WM_LOG_FATAL(("WmMem_ReleasePartition : APIPartitionRelease Failed PartitionTag[0x%X] size[0x%X] core_status[0x%X]",
                    wm_mem_partition_tag, WM_MAX_MEMORY, core_status));
        }
        else
        {
            WM_LOG_INFO1(("WmMem_ReleasePartition : APIPartitionRelease Success size[%u] Tag[0x%X]",
                WM_MAX_MEMORY,
                wm_mem_partition_tag ));
            wm_mem_partition_tag = NULL;
        }
    }
    else
    {
        WM_LOG_INFO1(("WmMem_ReleasePartition : Partition not created size[%u] Tag[0x%X]",
            WM_MAX_MEMORY,
            wm_mem_partition_tag ));
        core_status = OK;
    }

    ret_status = ((core_status == OK)? WM_STATUS_SUCCESS: WM_STATUS_FAILED);

    WM_LOG_FN_EXIT(ret_status);
    return ret_status;
}

