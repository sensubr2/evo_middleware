/*
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 *
 * File :        umr_mem.h
 * Description : UMR memory pool wrappers.
 */

#ifndef UMR_MEM_H_INCLUDED
#define UMR_MEM_H_INCLUDED

#include <stddef.h>
#include "system_common.h"
#include "memman_api.h"

#define UMR_SECTION_MEMPOOL         "UMR_SECTION_MEMPOOL"
#define UMR_POOL_SIZE               "UMR_MEM_POOL_SIZE"
#define UMR_POOL_NAME               "UMR_MEM_POOL_NAME"

#define UMR_CONFIG_FILE             "umr.cfg"

#define UMR_MAX_CONFIG_LENGTH      (25)

/** @cond PRIVATE_API */

/** @defgroup UMR_MEM Memory allocation wrapper
 * @ingroup UMR_COMMON
 *
 * The UMR memory wrapper hides (some of) the detail of memory pools
 * from the rest of the component.
 *
 * A server pool is provided along with a system pool that is used with
 * SYSTEMUTIL etc. This is to separate UMR's memory usage from SYSTEMUTIL
 * memory usage.
 */
SYSTEM_STATUS UMR_MEM_POOL_Create (void);
void* UMR_MEM_POOL_AllocateMemory(
                                uint32_t  size_to_allocate);
SYSTEM_STATUS UMR_MEM_POOL_FreeMemory (void * umr_alloc_ptr);
void* UMR_MEM_POOL_CtxAllocMem(ULONG size);
SYSTEM_STATUS UMR_MEM_POOL_CtxFreeMem(void *ptBuffer);
SYSTEM_STATUS UMR_MEM_POOL_Destroy (void);
#endif /* UMR_MEM_H_INCLUDED */

