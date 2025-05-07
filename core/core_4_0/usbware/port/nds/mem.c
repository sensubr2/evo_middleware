/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include "includes.h"
#include "hal.h"

/* Allocate memory region */
void *os_malloc(uint32_t size, uint16_t flags)
{
    void *ptr;

    ptr = malloc(size);

    if (ptr && (flags & M_ZERO))
	memset(ptr, 0, size);

    return ptr;
}

/* Free memory region */
void os_free(void *addr)
{
    free(addr);
}

/* Allocate DMA-able memory region */
result_t os_dma_alloc(uint32_t size, void **vaddr, void **paddr, uint16_t flags,
    void **cookie)
{
    return hal_dma_alloc_memory(size, vaddr, paddr, flags, cookie);
}

/* Free DMA-able memory region */
void os_dma_free(void *cookie)
{
    hal_dma_free_memory(cookie);
}

/* Flush the cache to the RAM */
void os_cache_flush(mem_desc_h membuf, uint32_t size)
{
}

/* Mark the cache as invalidate */
void os_cache_invalidate(mem_desc_h membuf, uint32_t size)
{
}

