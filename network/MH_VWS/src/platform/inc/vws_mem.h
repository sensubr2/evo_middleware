/*
 * Copyright (c) Cisco Systems, Inc. 2013
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Cisco and may not be used except in accordance with the terms of
 * the licence that you have entered into with Cisco.  Use of
 * this material without an express licence from Cisco shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 *
 * File :        vws_mem.h
 * Description : VWS memory pool wrappers.
 */

#ifndef VWS_MEM_H_INCLUDED
#define VWS_MEM_H_INCLUDED

#include <stddef.h>
#include "system_common.h"
#include "vws_mem_cfg.h"
#include "memman_api.h"

typedef struct
{
    uint32_t free_size;
    uint32_t total_size;
    uint32_t header_size;
    uint32_t allocated_size;
}MEMORY_STATISTICS;

/** @cond PRIVATE_API */

/** @defgroup VWS_MEM Memory allocation wrapper
 * @ingroup VWS_COMMON
 *
 * The VWS memory wrapper hides (some of) the detail of memory pools
 * from the rest of the component.
 *
 * It also provides a memory pool that can be used by the common code
 * in the client and server. The common thread code uses these
 * functions with SYSTEMUTIL.
 */

/** @addtogroup VWS_MEM
 * @{
 */

/** Initialise */
SYSTEM_STATUS VWS_InitMemory(void);

/** Uninitialise */
SYSTEM_STATUS VWS_UninitMemory(void);

/** Setup VWS memory pools.
 *
 * @param[in] cfg Server configuration, including memory pool
 * configuration details.
 *
 * @return VWS_STATUS_OK memory pools setup.
 *
 * @return VWS_STATUS_FAILED memory pools not setup.
 */
SYSTEM_STATUS VWS_ConfigureMemory(const struct vws_mem_cfg *cfg);

/** Free up server memory pools
 *
 * @return VWS_STATUS_OK - return this value regardless
 */
SYSTEM_STATUS VWS_UnconfigureMemory(void);

/** Get the size of the free memory in the system pool.
 *
 * @return Free memory in bytes.
 */
uint32_t VWS_MemPool_getFreeSize(void);

/** Allocate memory from the system pool.
 *
 * @param[in] size Number of bytes to allocate
 *
 * @return Pointer to allocated memory.
 *
 * @retval NULL if memory cannot be allocated.
 */
#ifdef ENABLE_VWS_MEMORY_PROFILING
void *VWS_Alloc_Debug(const char *file, const char *func, long line, size_t size);
#define VWS_alloc(size)    VWS_Alloc_Debug(__FILE__, __func__, __LINE__, size)
#else
void *VWS_alloc(size_t size);
#endif

/** Allocate memory from the system pool for an array.
 *
 * The allocated memory is zeroed.
 *
 * @param[in] nelem Number of elements to allocate
 *
 * @param[in] elsize Size of elements to allocate
 *
 * @return Pointer to allocated memory.
 *
 * @retval NULL if memory cannot be allocated.
 */
#ifdef ENABLE_VWS_MEMORY_PROFILING
void *VWS_Calloc_Debug(const char *file, const char *func, long line, size_t nelem, size_t elsize);
#define VWS_calloc(nelem, elsize)    VWS_Calloc_Debug(__FILE__, __func__, __LINE__, nelem, elsize)
#else
void *VWS_calloc(size_t nelem, size_t elsize);
#endif

/** Reallocate a memory block (to a different size)
 *
 * @param[in] ptr Pointer to memory previously allocated by #VWS_alloc, or
 *                NULL which will operate the same as a call to #VWS_alloc.
 *
 * @param[in] size New number of bytes for memory block.
 *
 * @return NULL if the memory cannot be allocated
 */
#ifdef ENABLE_VWS_MEMORY_PROFILING
void *VWS_Realloc_Debug(const char *file, const char *func, long line, void *ptr, size_t size);
#define VWS_realloc(ptr, size)    VWS_Realloc_Debug(__FILE__, __func__, __LINE__, ptr, size)
#else
void *VWS_realloc(void *ptr, size_t size);
#endif

/** Release memory previously allocated from the system pool.
 *
 * The content of the memory block is preserved (upto \p size).
 *
 * @param[in] ptr Pointer to memory previously allocated by
 * #VWS_alloc.
 *
 */
#ifdef ENABLE_VWS_MEMORY_PROFILING
SYSTEM_STATUS VWS_Free_Debug(const char *file, const char *func, long line, void *ptr);
#define VWS_free(ptr)    VWS_Free_Debug(__FILE__, __func__, __LINE__, ptr)
#else
SYSTEM_STATUS VWS_free(void *ptr);
#endif

/** Print the memory usage of VWS component in the system pool.
 *
 * @return None
 */
void VWS_Memory_PrintStats(MEMORY_STATISTICS *memory_statistics);
/** @} */

/** @endcond */

#endif /* VWS_MEM_H_INCLUDED */

