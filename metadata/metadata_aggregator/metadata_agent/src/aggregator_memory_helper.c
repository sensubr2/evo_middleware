/*
   Copyright (c) NDS Limited Now part of Cisco: 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#include "aggregator_memory_helper.h"

MEMMAN_API_MemoryPoolHandle *f_aggregator_pool = NULL;

MAG_STATUS InitAggregatorMemoryHelper(MEMORY_HELPER_CONFIGURATION * memory_configuration)
{
    SYSTEM_STATUS memman_ret_status = MEMMAN_API_STATUS_OK;


    memman_ret_status = MEMMAN_API_MemoryPoolCreateFixedSizeP(&f_aggregator_pool,
                                                             (char *)memory_configuration->pool_name,
                                                             NULL,
                                                             memory_configuration->pool_size);
    if((MEMMAN_API_STATUS_OK == memman_ret_status) || (memman_ret_status == MEMMAN_API_STATUS_POOL_EXISTS))
    return MAG_STATUS_OK;

    return MAG_STATUS_INIT_FAILED;
}

MAG_STATUS DeInitAggregatorMemoryHelper(void)
{
     SYSTEM_STATUS memman_ret_status = MEMMAN_API_STATUS_OK;

    memman_ret_status = MEMMAN_API_MemoryPoolDestroyP(f_aggregator_pool);

    if(MEMMAN_API_STATUS_OK == memman_ret_status)
        return MAG_STATUS_OK;

    return MAG_STATUS_ERR;
}

void *AggregatorMgrAllocMemory(uint32_t size)
{
    void *ptr = NULL;

    ptr = MEMMAN_API_AllocStaticP(GetAggregatorHelperPool(), size);

    return ptr;
}

SYSTEM_STATUS AggregatorMgrFreeMemory(void *ptr)
{
    SYSTEM_STATUS sys_status;

    sys_status = MEMMAN_API_FreeStaticP(GetAggregatorHelperPool(), ptr);

    if(MEMMAN_API_STATUS_OK == sys_status)
    {
        sys_status = SYSTEM_STATUS_OK;
    }

    return sys_status;
}

MEMMAN_API_MemoryPoolHandle *GetAggregatorHelperPool()
{
    return f_aggregator_pool;
}

