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
 * File :        ums_mem.c
 * Description : UMS heap allocation wrappers.
 */
#include <stddef.h>
#include <stdint.h>
#include "system_common.h"
#include "memman.h"
#include "memman_api.h"
#include "ums_common.h"
#include "ums_cfg.h"

#include "ums_diag.h"

/* We need to include the memwatch headers to redirect all memory
 * allocation into a library to catch bad usage patterns.
 *
 * Since all our memory allocation is done through local wrappers,
 * memwatch would not tell us much that is interesting (i.e. it would
 * always report problems in the wrappers).
 *
 * Therefore if memwatch is being used, we call a special set of
 * wrapper functions that pass the actual locations of the alloc/free
 * calls onto the checking library.
 */
#ifdef UMS_MEMWATCH
#include "memwatch.h"
#include "memwatch_memman_fake.h"
#endif

#include "ums.h"
#include "ums_mem.h"
#include "ums_cfg_mem.h"

/*******************/
/* Local variables */
/*******************/

/** Memory pool for use by SYSTEMUTIL */
static MEMMAN_API_MemoryPoolHandle *f_ums_sys_pool;

/** Server memory pool */
static MEMMAN_API_MemoryPoolHandle *f_ums_mem_pool;

/**********************/
/* Exported functions */
/**********************/

SYSTEM_STATUS UMS_ConfigurePool(MEMMAN_API_MemoryPoolHandle **pool,
                                const struct UMS_MemConfig *cfg)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    SYSTEM_STATUS m_status;
    UMS_DECLARE_FN();

    m_status = MEMMAN_API_MemoryPoolCreateFixedSizeP(pool,
                                                     (char *)cfg->pool_name,
                                                     NULL,
                                                     cfg->pool_size);

    if ((m_status != MEMMAN_API_STATUS_OK) &&
        (m_status != MEMMAN_API_STATUS_POOL_EXISTS))
    {
        UMS_LOG_ERROR(("Failed to create memman pool %s", cfg->pool_name));
        status = UMS_STATUS_FAILED;
    }
    /* else the pool was either created normally, or
     * it was already created. The pool handle is valid. */

    return status;
}

void UMS_UnconfigurePool(MEMMAN_API_MemoryPoolHandle *pool)
{
    /* Free memory pool */
    (void) MEMMAN_API_MemoryPoolDestroyP(pool);
}

SYSTEM_STATUS UMS_InitMemory(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;

    if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_Init()))
    {
        status = UMS_STATUS_FAILED;
    }

    return status;
}

SYSTEM_STATUS UMS_UninitMemory(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;

    if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_Term()))
    {
        status = UMS_STATUS_FAILED;
    }

    return status;
}

SYSTEM_STATUS UMS_ConfigureMemory(const struct UMS_Configuration *cfg)
{
    SYSTEM_STATUS status;

    /* Configure the main memory pool */
    status = UMS_ConfigurePool(&f_ums_mem_pool, &cfg->ums_mem);

    if (status == UMS_STATUS_OK)
    {
        /* Configure the system pool */
        status = UMS_ConfigurePool(&f_ums_sys_pool, &cfg->sys_mem);

        if (status != UMS_STATUS_OK)
        {
            UMS_UnconfigurePool(f_ums_mem_pool);
        }
    }

    return status;
}

SYSTEM_STATUS UMS_UnconfigureMemory(void)
{
    /* Free the system pool */
    UMS_UnconfigurePool(f_ums_sys_pool);

    /* Free the main memory pool */
    UMS_UnconfigurePool(f_ums_mem_pool);

    return UMS_STATUS_OK;
}

#ifndef UMS_MEMWATCH
void *UMS_SYS_alloc(size_t size)
{
    return MEMMAN_API_AllocStaticP(f_ums_sys_pool, (uint32_t) size);
}

void *UMS_SYS_calloc(size_t nelem, size_t elsize)
{
    return MEMMAN_API_CallocStaticP(f_ums_sys_pool, (uint32_t) nelem,
                                    (uint32_t) elsize);
}

void *UMS_SYS_realloc(void *ptr, size_t size)
{
    return MEMMAN_API_ReallocStaticP(f_ums_sys_pool, ptr, (uint32_t) size);
}

SYSTEM_STATUS UMS_SYS_free(void *ptr)
{
    return MEMMAN_API_FreeStaticP(f_ums_sys_pool, ptr);
}

#else

/* Tell memwatch where we were called from */
void *memwatch_UMS_SYS_alloc(size_t size, const char* file, int line)
{
    return fakeMEMMAN_API_AllocStaticP(f_ums_sys_pool, size,
                                       file, line);
}

/* Tell memwatch where we were called from */
void *memwatch_UMS_SYS_calloc(size_t nelem, size_t elsize,
                              const char* file, int line)
{
    return fakeMEMMAN_API_CallocStaticP(f_ums_sys_pool, nelem, elsize,
                                        file, line);
}

/* Tell memwatch where we were called from */
void *memwatch_UMS_SYS_realloc(void *ptr, size_t size,
                               const char* file, int line)
{
    return fakeMEMMAN_API_ReallocStaticP(f_ums_sys_pool, ptr, size,
                                         file, line);
}

/* Tell memwatch where we were called from */
SYSTEM_STATUS memwatch_UMS_SYS_free(void *ptr, const char* file, int line)
{
    return fakeMEMMAN_API_FreeStaticP(f_ums_sys_pool, ptr, file, line);
}

#endif /* UMS_MEMWATCH */

#ifndef UMS_MEMWATCH
void *UMS_SV_alloc(size_t size)
{
    return MEMMAN_API_AllocStaticP(f_ums_mem_pool, (uint32_t) size);
}

void *UMS_SV_calloc(size_t nelem, size_t elsize)
{
    return MEMMAN_API_CallocStaticP(f_ums_mem_pool, (uint32_t) nelem,
                                    (uint32_t) elsize);
}

void *UMS_SV_realloc(void *ptr, size_t size)
{
    return MEMMAN_API_ReallocStaticP(f_ums_mem_pool, ptr, (uint32_t) size);
}

SYSTEM_STATUS UMS_SV_free(void *ptr)
{
    return MEMMAN_API_FreeStaticP(f_ums_mem_pool, ptr);
}

#else

/* Tell memwatch where we were called from */
void *memwatch_UMS_SV_alloc(size_t size, const char* file, int line)
{
    return fakeMEMMAN_API_AllocStaticP(f_ums_mem_pool, size,
                                       file, line);
}

/* Tell memwatch where we were called from */
void *memwatch_UMS_SV_calloc(size_t nelem, size_t elsize,
                             const char* file, int line)
{
    return fakeMEMMAN_API_CallocStaticP(f_ums_mem_pool, nelem, elsize,
                                        file, line);
}

/* Tell memwatch where we were called from */
void *memwatch_UMS_SV_realloc(void *ptr, size_t size,
                              const char* file, int line)
{
    return fakeMEMMAN_API_ReallocStaticP(f_ums_mem_pool, ptr, size,
                                         file, line);
}

/* Tell memwatch where we were called from */
SYSTEM_STATUS memwatch_UMS_SV_free(void *ptr, const char* file, int line)
{
    return fakeMEMMAN_API_FreeStaticP(f_ums_mem_pool, ptr, file, line);
}

#endif /* UMS_MEMWATCH */

