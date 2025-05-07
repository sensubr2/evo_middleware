/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _PORT_MEM_H_
#define _PORT_MEM_H_

#define M_ZERO          0x0001          /* BZero the allocation */
#define M_CACHABLE      0x0002          /* Request cachable buffer */
#define M_PAGE_ALIGN    0x0004          /* Must not cross page boundaries */

void *os_malloc(uint32_t size, uint16_t flags);
void os_free(void *addr);

result_t os_dma_alloc(uint32_t size, void **vaddr, void **paddr, uint16_t flags,
    void **cookie);
void os_dma_free(void *cookie);

void os_cache_flush(mem_desc_h membuf, uint32_t size);
void os_cache_invalidate(mem_desc_h membuf, uint32_t size);
#endif

