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
 * File :        ums_mem.h
 * Description : UMS memory pool wrappers.
 */

#ifndef UMS_MEM_H_INCLUDED
#define UMS_MEM_H_INCLUDED

#include <stddef.h>
#include "system_common.h"
#include "memman_api.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_MEM Memory allocation wrapper
 * @ingroup UMS_COMMON
 *
 * The UMS memory wrapper hides (some of) the detail of memory pools
 * from the rest of the component.
 *
 * A server pool is provided along with a system pool that is used with
 * SYSTEMUTIL etc. This is to separate UMS's memory usage from SYSTEMUTIL
 * memory usage.
 */

/** @addtogroup UMS_MEM
 * @{
 */

#ifndef UMS_MEMWATCH
/** Allocate memory from the system pool.
 *
 * @param[in] size - number of bytes to allocate
 * @return Pointer to allocated memory.
 * @retval NULL if memory cannot be allocated.
 */
void *UMS_SYS_alloc(size_t size);

/** Allocate memory from the system pool for an array.
 *
 * The allocated memory is zeroed.
 *
 * @param[in] nelem - number of elements to allocate
 * @param[in] elsize - size of elements to allocate
 * @return Pointer to allocated memory.
 * @retval NULL if memory cannot be allocated.
 */
void *UMS_SYS_calloc(size_t nelem, size_t elsize);

/** Reallocate a memory block (to a different size).
 *
 * @param[in] ptr - pointer to memory previously allocated by #UMS_SYS_alloc.
 * @param[in] size - new number of bytes for memory block.
 * @return NULL if the memory cannot be allocated
 */
void *UMS_SYS_realloc(void *ptr, size_t size);

/** Release memory previously allocated from the system pool.
 *
 * The content of the memory block is preserved (upto \p size).
 *
 * @param[in] ptr Pointer to memory previously allocated by #UMS_SYS_alloc.
 * @retval MEMMAN_API_STATUS_OK
 * @retval MEMMAN_API_STATUS_NOT_BLOCK
 * @retval MEMMAN_API_STATUS_INVALID_PARAMETER
 * @retval MEMMAN_API_STATUS_ALREADY_FREE
 * @retval MEMMAN_API_STATUS_BAD_BLOCK_ADDRESS
 * @retval MEMMAN_API_STATUS_CORRUPTED
 */
SYSTEM_STATUS UMS_SYS_free(void *ptr);

/** Allocate memory from the server's main memory pool.
 *
 * @param[in] size - number of bytes to allocate.
 * @return Pointer to allocated memory.
 * @retval NULL if memory cannot be allocated.
 */
void *UMS_SV_alloc(size_t size);

/** Allocate memory from the server's main memory pool for an array.
 *
 * The allocated memory is zeroed.
 *
 * @param[in] nelem - number of elements to allocate
 * @param[in] elsize - size of elements to allocate
 * @return Pointer to allocated memory.
 * @retval NULL if memory cannot be allocated.
 */
void *UMS_SV_calloc(size_t nelem, size_t elsize);

/** Reallocate a memory block (to a different size)
 *
 * @param[in] ptr - pointer to memory previously allocated by #UMS_SV_alloc.
 * @param[in] size - new number of bytes for memory block.
 * @return NULL if the memory cannot be allocated
 */
void *UMS_SV_realloc(void *ptr, size_t size);

/** Release memory previously allocated from the server's main memory pool.
 *
 * The content of the memory block is preserved (upto \p size).
 *
 * @param[in] ptr Pointer to memory previously allocated by #UMS_SV_alloc.
 * @return MEMMAN_API_STATUS_OK
 * @return MEMMAN_API_STATUS_NOT_BLOCK
 * @return MEMMAN_API_STATUS_INVALID_PARAMETER
 * @return MEMMAN_API_STATUS_ALREADY_FREE
 * @return MEMMAN_API_STATUS_BAD_BLOCK_ADDRESS
 * @return MEMMAN_API_STATUS_CORRUPTED
 */
SYSTEM_STATUS UMS_SV_free(void *ptr);

#else
void *memwatch_UMS_SYS_alloc(size_t size, const char* file, int line);
void *memwatch_UMS_SYS_calloc(size_t nelem, size_t elsize,
                              const char* file, int line);
void *memwatch_UMS_SYS_realloc(void *ptr, size_t size,
                               const char* file, int line);
SYSTEM_STATUS memwatch_UMS_SYS_free(void *ptr, const char* file, int line);

#define UMS_SYS_alloc(s) memwatch_UMS_SYS_alloc((s), __FILE__, __LINE__)
#define UMS_SYS_calloc(n, e) memwatch_UMS_SYS_calloc((n), (e), \
                                                     __FILE__, __LINE__)
#define UMS_SYS_realloc(p, s) memwatch_UMS_SYS_realloc((p), (s), \
                                                       __FILE__, __LINE__)
#define UMS_SYS_free(p) memwatch_UMS_SYS_free((p), __FILE__, __LINE__)


void *memwatch_UMS_SV_alloc(size_t size, const char* file, int line);
void *memwatch_UMS_SV_calloc(size_t nelem, size_t elsize,
                             const char* file, int line);
void *memwatch_UMS_SV_realloc(void *ptr, size_t size,
                              const char* file, int line);
SYSTEM_STATUS memwatch_UMS_SV_free(void *ptr, const char* file, int line);

#define UMS_SV_alloc(s) memwatch_UMS_SV_alloc((s), __FILE__, __LINE__)
#define UMS_SV_calloc(n, e) memwatch_UMS_SV_calloc((n), (e), \
                                                   __FILE__, __LINE__)
#define UMS_SV_realloc(p, s) memwatch_UMS_SV_realloc((p), (s), \
                                                     __FILE__, __LINE__)
#define UMS_SV_free(p) memwatch_UMS_SV_free((p), __FILE__, __LINE__)

#endif /* UMS_MEMWATCH */

/** @} */

/** @endcond */

#endif /* UMS_MEM_H_INCLUDED */
