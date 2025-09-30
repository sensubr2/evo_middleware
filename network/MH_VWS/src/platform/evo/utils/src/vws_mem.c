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
 * File :        vws_mem.c
 * Description : VWS heap allocation wrappers.
 */
#include <stddef.h>
#include <stdint.h>
#include "system_common.h"
#include "memman.h"
#include "memman_api.h"
#include "vws_common.h"
#include "vws_mem_cfg.h"

#include "vwss_diag.h"
#include "vwss_private.h"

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

#include "vws_mem.h"

/** Configuration section for memory resources. */
#define MEM_CONFIG "VWS_MEMORY_CONFIGURATION"

/** Static storage for configuration */
static struct vws_mem_cfg f_mem_cfg;

/** VWS configuration file */
static const char f_vws_config_filename[] = "vwss.cfg";

/** Name for main memory pool. */
#define POOL_NAME "POOL_NAME"
/** Size of main memory pool. */
#define POOL_SIZE "POOL_SIZE"
/** Flags for main memory pool. */
#define POOL_FLAGS "POOL_FLAGS"

#ifdef ENABLE_VWS_MEMORY_PROFILING
/** VWS Memory Logs routing to file */
static const char f_vws_mem_log_filename[] = "vwss_mem_log.txt";
static FILE *f = NULL;
#endif

/** Array of all VWS configuration settings */
static const struct vws_cfg_element f_vws_settings[] =
{
    { MEM_CONFIG, POOL_NAME,  VWS_CFG_EL_TYPE_STRING,  &f_mem_cfg.pool_name[0] },
    { MEM_CONFIG, POOL_FLAGS, VWS_CFG_EL_TYPE_INTEGER, &f_mem_cfg.pool_flags },
    { MEM_CONFIG, POOL_SIZE,  VWS_CFG_EL_TYPE_INTEGER, &f_mem_cfg.pool_size },
};

static SYSTEM_STATUS    VWS_ConfigurePool(MEMMAN_API_MemoryPoolHandle **pool,const struct vws_mem_cfg *cfg);
static void             VWS_UnconfigurePool(MEMMAN_API_MemoryPoolHandle *pool);

/** VWS memory pool */
static MEMMAN_API_MemoryPoolHandle *f_vws_mem_pool = NULL;


void VWS_Memory_PrintStats(MEMORY_STATISTICS *memory_statistics)
{
    uint32_t mem_value1 = 0;
    uint32_t mem_value2 = 0;
    uint32_t mem_value3 = 0;
    uint32_t mem_value4 = 0;

    VWSS_LOG_FN_ENTRY();

    mem_value1 = MEMMAN_API_GetMemorySizeP(f_vws_mem_pool, MEMMAN_API_MemInfoPoolFreeSize);
    mem_value2 = MEMMAN_API_GetMemorySizeP(f_vws_mem_pool, MEMMAN_API_MemInfoPoolTotalSize);
    mem_value3 = MEMMAN_API_GetMemorySizeP(f_vws_mem_pool, MEMMAN_API_MemInfoBlockHeaderSize);
    mem_value4 = MEMMAN_API_GetMemorySizeP(f_vws_mem_pool, MEMMAN_API_MemInfoMaxAllocatedSize);

    VWSS_LOG_INFO(("MEMORY_PROFILE: VWS Memory stats: Free:%u, Total:%u, Head:%u, Allocated:%u",
        mem_value1, mem_value2, mem_value3, mem_value4));

    if (NULL != memory_statistics)
    {
        memory_statistics->free_size        = mem_value1;
        memory_statistics->total_size       = mem_value2;
        memory_statistics->header_size      = mem_value3;
        memory_statistics->allocated_size   = mem_value4;
    }
}

/** Configure a memory pools
 *
 * Configuration is read from the input structure.
 *
 * @param[out] pool The handle to the memory pool.
 *
 * @param[in] cfg configuration of the pool.
 *
 * @retval VWS_STATUS_OK Pool configured.
 *
 * @retval VWS_STATUS_FAILED Pool not ready.
 */
static SYSTEM_STATUS VWS_ConfigurePool(MEMMAN_API_MemoryPoolHandle **pool,
                                const struct vws_mem_cfg *cfg)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    SYSTEM_STATUS m_status;
    VWSS_LOG_FN_ENTRY();

    m_status = MEMMAN_API_MemoryPoolCreateP(pool,
                                            (char *)cfg->pool_name,
                                            cfg->pool_flags,
                                            NULL,
                                            cfg->pool_size,
                                            MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                            0u);

    if ((m_status != MEMMAN_API_STATUS_OK) &&
        (m_status != MEMMAN_API_STATUS_POOL_EXISTS))
    {
        VWSS_LOG_ERROR(("Failed to create memman pool"));
        status = VWS_STATUS_FAILED;
    }
    /* else the pool was either created normally, or
     * it was already created. The pool handle is valid. */

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/** Free the memory pool
 *
 * @param[in] pool Handle to the memory pool to release.
 */
static void VWS_UnconfigurePool(MEMMAN_API_MemoryPoolHandle *pool)
{
    /* Free memory pool */
    (void) MEMMAN_API_MemoryPoolDestroyP(pool);
}

SYSTEM_STATUS VWS_InitMemory(void)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_Init()))
    {
        status = VWS_STATUS_FAILED;
    }
    else
    {
        if (VWS_CMN_ReadConfiguration(f_vws_config_filename,
                                    &f_vws_settings[0],
                                    ARRAY_SIZE(f_vws_settings)) != VWS_STATUS_OK)
        {
            status = VWS_STATUS_FAILED;
        }
        else
        {
            VWSS_LOG_INFO(("Memory Configuration Pool Name : %s    Pool Size: %d",
                f_mem_cfg.pool_name, f_mem_cfg.pool_size));
            status = VWS_ConfigureMemory(&f_mem_cfg);
        }
    }
#ifdef ENABLE_VWS_MEMORY_PROFILING
    f = fopen(f_vws_mem_log_filename,"a");
#endif

    return status;
}

SYSTEM_STATUS VWS_UninitMemory(void)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;

    if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_Term()))
    {
        status = VWS_STATUS_FAILED;
    }

    VWS_UnconfigureMemory();

#ifdef ENABLE_VWS_MEMORY_PROFILING
    if (f)
    {
        fclose(f);
    }
#endif

    return status;
}

/******************************************************************************
 * Set up memory pool according to specified settings
 ******************************************************************************/
SYSTEM_STATUS VWS_ConfigureMemory(const struct vws_mem_cfg *cfg)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;

    /* Configure the main memory pool */
    status = VWS_ConfigurePool(&f_vws_mem_pool, cfg);

    return status;
}

/******************************************************************************
 * Free up memory pool that we allocated
 ******************************************************************************/
SYSTEM_STATUS VWS_UnconfigureMemory(void)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;

    /* Free the main memory pool */
    VWS_UnconfigurePool(f_vws_mem_pool);
    f_vws_mem_pool = NULL;

    return status;
}

uint32_t VWS_MemPool_getFreeSize(void)
{
    return MEMMAN_API_GetMemorySizeP(f_vws_mem_pool, MEMMAN_API_MemInfoPoolFreeSize);
}

#ifdef ENABLE_VWS_MEMORY_PROFILING
void *VWS_Alloc_Debug(const char *file, const char *func, long line, size_t size)
#else
void *VWS_alloc(size_t size)
#endif
{
    uint32_t *ptr = NULL;

#ifdef ENABLE_VWS_MEMORY_PROFILING
    MEMORY_STATISTICS memory_statistics = {0};

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("MEMORY_PROFILE: VWS_Alloc() Called from File[%d]:%s, Funct:%s\n Malloc Size:%d",
        line, file, func, size));
#endif

    ptr = MEMMAN_API_AllocStaticP(f_vws_mem_pool, (uint32_t) size);

#ifdef ENABLE_VWS_MEMORY_PROFILING
    if(f)
    {
        if (ptr)
        {
            fprintf(f, "MEMORY_PROFILE: VWS_Malloc[SUCCESS] Called from File[%s] Func[%s] Line[%ld]=> Malloc Size:%d Allocated Addr:%x\n",
            file, func, line, size, ptr);
        }
        else
        {
            fprintf(f, "MEMORY_PROFILE: VWS_Malloc[FAIL] Called from File[%s] Func[%s] Line[%ld]=> Malloc Size:%d\n",
            file, func, line, size);
        }

        VWS_Memory_PrintStats(&memory_statistics);

        fprintf(f, "MEMORY_PROFILE: VWS Memory stats: Free:%u, Total:%u, Head:%u, Allocated:%u\n",
            memory_statistics.free_size, memory_statistics.total_size,
            memory_statistics.header_size, memory_statistics.allocated_size);
    }
#endif

    return ptr;
}


#ifdef ENABLE_VWS_MEMORY_PROFILING
void *VWS_Calloc_Debug(const char *file, const char *func, long line, size_t nelem, size_t elsize)
#else
void *VWS_calloc(size_t nelem, size_t elsize)
#endif
{
    uint32_t *ptr = NULL;

#ifdef ENABLE_VWS_MEMORY_PROFILING
    MEMORY_STATISTICS memory_statistics = {0};

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("MEMORY_PROFILE: VWS_Calloc() Called from File[%d]:%s, Funct:%s\n Malloc Size:%d",
        line, file, func, nelem*elsize));
#endif

    ptr = MEMMAN_API_CallocStaticP(f_vws_mem_pool, (uint32_t) nelem,
                                    (uint32_t) elsize);

#ifdef ENABLE_VWS_MEMORY_PROFILING
    if(f)
    {
        if (ptr)
        {
            fprintf(f,"MEMORY_PROFILE: VWS_Calloc[SUCCESS] Called from File[%s] Func[%s] Line[%ld]=> Malloc Size:%d Allocated Addr:%x\n",
                file, func, line, nelem*elsize, ptr);
        }
        else
        {
            fprintf(f,"MEMORY_PROFILE: VWS_Calloc[FAIL] Called from File[%s] Func[%s] Line[%ld]=> Malloc Size:%d\n",
                file, func, line, nelem*elsize);
        }

        VWS_Memory_PrintStats(&memory_statistics);

        fprintf(f, "MEMORY_PROFILE: VWS Memory stats: Free:%u, Total:%u, Head:%u, Allocated:%u\n",
            memory_statistics.free_size, memory_statistics.total_size,
            memory_statistics.header_size, memory_statistics.allocated_size);
    }
#endif

    return ptr;
}

#ifdef ENABLE_VWS_MEMORY_PROFILING
void *VWS_Realloc_Debug(const char *file, const char *func, long line, void *ptr, size_t size)
#else
void *VWS_realloc(void *ptr, size_t size)
#endif
{
#ifdef ENABLE_VWS_MEMORY_PROFILING
    MEMORY_STATISTICS memory_statistics = {0};

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("MEMORY_PROFILE: VWS_Realloc() Called from File[%d]:%s, Funct:%s\n Malloc Size:%d",
        line, file, func, size));
    if (f)
    {
        fprintf(f, "MEMORY_PROFILE: VWS_Realloc() Called from File[%s] Func[%s] Line[%ld]=> Malloc Size:%d\n",
            file, func, line, size);

        VWS_Memory_PrintStats(&memory_statistics);

        fprintf(f, "MEMORY_PROFILE: VWS Memory stats: Free:%u, Total:%u, Head:%u, Allocated:%u\n",
            memory_statistics.free_size, memory_statistics.total_size,
            memory_statistics.header_size, memory_statistics.allocated_size);
    }
#endif

    return MEMMAN_API_ReallocStaticP(f_vws_mem_pool, ptr, (uint32_t) size);
}

#ifdef ENABLE_VWS_MEMORY_PROFILING
SYSTEM_STATUS VWS_Free_Debug(const char *file, const char *func, long line, void *ptr)
#else
SYSTEM_STATUS VWS_free(void *ptr)
#endif
{
    SYSTEM_STATUS status;

#ifdef ENABLE_VWS_MEMORY_PROFILING
    MEMORY_STATISTICS memory_statistics = {0};

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("MEMORY_PROFILE: VWS_Free(%p) Called from File[%d]:%s, Funct:%s",
        ptr, line, file, func));
#endif

    status = MEMMAN_API_FreeStaticP(f_vws_mem_pool, ptr);

#ifdef ENABLE_VWS_MEMORY_PROFILING
    if (f)
    {
        if (MEMMAN_API_STATUS_OK != status)
        {
            fprintf(f,"MEMORY_PROFILE: VWS_Free[FAIL] Called from File[%s] Func[%s] Line[%ld]=> Free Addr:%p\n",
            file, func, line, ptr);
            VWSS_LOG_ERROR(("Failed to free memory status 0x%X", status));
        }
        else
        {
            fprintf(f,"MEMORY_PROFILE: VWS_Free[SUCCESS] Called from File[%s] Func[%s] Line[%ld]=> Free Addr:%p\n",
            file, func, line, ptr);
            VWS_Memory_PrintStats(&memory_statistics);
            fprintf(f, "MEMORY_PROFILE: VWS Memory stats: Free:%u, Total:%u, Head:%u, Allocated:%u\n",
                memory_statistics.free_size, memory_statistics.total_size,
                memory_statistics.header_size, memory_statistics.allocated_size);
        }
    }
#endif

    VWSS_LOG_FN_EXIT(status);
    return status;
}