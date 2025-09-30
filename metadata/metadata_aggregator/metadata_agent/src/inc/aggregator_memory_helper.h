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
#ifndef AGGREGATOR_MEMORY_HELPER__
#define AGGREGATOR_MEMORY_HELPER__

#include <stdint.h>
#include "system_common.h"
#include "memman.h"
#include "magtype.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct memory_helper_configuration
{
    MAG_UBYTE  pool_name[MEMMAN_API_MAX_POOL_NAME_LEN];
    MAG_UINT32 pool_size;
}MEMORY_HELPER_CONFIGURATION;

MAG_STATUS InitAggregatorMemoryHelper(MEMORY_HELPER_CONFIGURATION * memory_configuration);
MAG_STATUS DeInitAggregatorMemoryHelper(void);

void *AggregatorMgrAllocMemory(uint32_t size);
SYSTEM_STATUS AggregatorMgrFreeMemory(void *ptr);
//todo block this for actual code
MEMMAN_API_MemoryPoolHandle *GetAggregatorHelperPool(void);


#ifdef __cplusplus
};
#endif /*__cplusplus*/

#endif /*AGGREGATOR_MEMORY_HELPER__*/

