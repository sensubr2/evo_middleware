/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include "test_port.h"
#include <test.h>

#define RAND_MALLOCS_BUF      24
#define RAND_MALLOCS_LOOPS    (3*RAND_MALLOCS_BUF)
#define RAND_FREE_START       (RAND_MALLOCS_BUF/2)
#define RAND_GET_SIZE(x)      ((x) + (1 << ((x)*4/9)))
#define RAND_INDEX_TO_DATA(i) ((uint8_t)((i)%9))

typedef struct rand_dma
{
    void *vaddr;
    jdma_handle handle;
} rand_dma_t;

static rand_dma_t rand_mallocs[RAND_MALLOCS_BUF];

void rand_memset(void *p, uint32_t size)
{
    while (size--)
        ((uint8_t *)p)[size] = RAND_INDEX_TO_DATA(size);
}

bool_t rand_memcheck(void *p, uint32_t size)
{
    while (size--)
    {
        if (((uint8_t *)p)[size] != RAND_INDEX_TO_DATA(size))
        {
            DBG_E(DTESTS, ("rand_memcheck: memory byte[%ld]=%u expected "
                "%u\n", size, ((uint8_t *)p)[size], RAND_INDEX_TO_DATA(size)));
            return 0;
        }
    }
    return 1;
}

static result_t rand_malloc(rand_dma_t *m, uint32_t size, bool_t dma)
{
    if (dma)
    {
        result_t rc;
        void *paddr;
        rc = jdma_alloc(size, 0, &m->vaddr, &paddr, 0, &m->handle);
        if (rc)
            m->vaddr = NULL;
        return rc;
    }
    else
    {
        m->vaddr = jmalloc(size, 0);
        if (!m->vaddr)
	{
	    DBG_E(DTESTS, ("rand_malloc: jmalloc failed\n"));
            return UWE_NOMEM;
	}
    }
    return UWE_OK;
}

void rand_free(rand_dma_t *m, bool_t dma)
{
    if (dma)
        jdma_free(m->handle);
    else
        jfree(m->vaddr);

    m->vaddr = NULL;
}

result_t test_mem_alloc_rand(bool_t dma)
{
    uint32_t i;
    result_t rc;
    
    for (i = 0; i < RAND_MALLOCS_LOOPS + RAND_FREE_START; i++)
    {
        if (i < RAND_MALLOCS_LOOPS)
        {
            uint32_t num = i % RAND_MALLOCS_BUF;

            rc = rand_malloc(&rand_mallocs[num], RAND_GET_SIZE(num), dma);
            if (rc)
            {
                DBG_E(DTESTS, ("port_mem_malloc_rand: rand_malloc failed,"
                    " error=%d\n", rc));
                goto Error;
            }

            rand_memset(rand_mallocs[num].vaddr, RAND_GET_SIZE(num));
        }

        if (i >= RAND_FREE_START)
        {
            uint32_t num = (i - RAND_FREE_START) % RAND_MALLOCS_BUF;

            if (!rand_memcheck(rand_mallocs[num].vaddr, RAND_GET_SIZE(num)))
            {
		DBG_E(DTESTS, ("port_mem_malloc_rand: rand_memcheck failed,"));
                rc = UWE_TEST_FAILED;
                goto Error;
            }
            rand_free(&rand_mallocs[num], dma);
        }
    }

    return UWE_OK;

Error:
    /* free all */
    for (i = 0; i < RAND_MALLOCS_BUF; i++)
    {
        if (rand_mallocs[i].vaddr)
            rand_free(&rand_mallocs[i], dma);
        rand_mallocs[i].vaddr = NULL;
    }

    return rc;
}

DEC_TEST(port_mem_malloc_rand)
{
    return test_mem_alloc_rand(0);
}

DEC_TEST(port_mem_dma_alloc_rand)
{
    return test_mem_alloc_rand(1);
}

DEC_TEST(port_mem_malloc)
{
    int32_t size, i, flags;
    uint8_t *ptr;
    result_t rc = UWE_OK;

    READ_PARAM_INT_OPTIONAL("size", size, 100);
    READ_PARAM_INT_OPTIONAL("flags", flags, 0);

    ptr = (uint8_t *)jmalloc((uint32_t)size, (uint16_t)flags);
    if (!ptr)
    {
	DBG_E(DTESTS, ("port_mem_malloc: jmalloc failed\n"));
	return UWE_TEST_FAILED;
    }
    
    /* Check M_ZERO */
    for (i = 0; i < size; i++)
    {
	if (flags & M_ZERO && ptr[i] != 0)
	{
	    DBG_E(DTESTS, ("port_mem_malloc: Memory was not zeroed\n"));	
	    rc = UWE_TEST_FAILED;
	    break;
	}
	/* Check the memory */
	ptr[i] = 0x1b;
	if (ptr[i] != 0x1b)
	{
	    DBG_E(DTESTS, ("port_mem_malloc: memory content different from "
		"expected\n"));
	    return UWE_TEST_FAILED;
	}
    }

    jfree(ptr);
    return rc;
}

DEC_TEST(port_mem_malloc_large)
{
    TEST_TRY_PARAM(TEST_PORT_MEM_MALLOC, "size = 10240");
    return UWE_OK;
}

DEC_TEST(port_mem_malloc_mzero)
{
    char str[100];
    j_sprintf(str, "flags = %d ", M_ZERO);
    TEST_TRY_PARAM(TEST_PORT_MEM_MALLOC, str);
    return UWE_OK;
}

DEC_TEST(port_mem_free)
{
    int32_t repeat, i;
    READ_PARAM_INT_OPTIONAL("repeat", repeat, 100);
    for (i = 0; i < repeat; i++)
    {
	TEST_TRY_PARAM(TEST_PORT_MEM_MALLOC, params);
    }
    return UWE_OK;
}

DEC_TEST(port_mem_dma_alloc)
{
    int32_t size, i, flags;
    uint8_t *ptr;
    void *paddr, *cookie, *tmp;
    result_t rc = UWE_OK;

    READ_PARAM_INT_OPTIONAL("size", size, 100);
    READ_PARAM_INT_OPTIONAL("flags", flags, 0);

    rc = jdma_alloc((uint32_t)size, 0, &tmp, &paddr, (uint16_t)flags, &cookie);
    ptr = (uint8_t *)tmp;
    if (rc)
    {
	DBG_E(DTESTS, ("port_mem_dma_alloc: jdma_alloc returned %d\n", rc));
	return rc;
    }

    /* Check M_ZERO */
    for (i = 0; i < size; i++)
    {
	if (flags & M_ZERO && ptr[i] != 0)
	{
	    DBG_E(DTESTS, ("port_mem_dma_alloc: M_ZERO was used, "
		"but ptr[%d] != 0\n", i));
	    rc = UWE_TEST_FAILED;
	    break;
	}
	/* Check the memory */
	ptr[i] = 0x1b;
	if (ptr[i] != 0x1b)
	{
	    DBG_E(DTESTS, ("port_mem_dma_alloc: memory content different from "
		"expected\n"));
	    rc = UWE_TEST_FAILED;
	    break;
	}
    }
   
    jdma_free(cookie);
    return rc;
}

DEC_TEST(port_mem_dma_alloc_mzero)
{
    char str[100];
    j_sprintf(str, "flags = %d ", M_ZERO);
    TEST_TRY_PARAM(TEST_PORT_MEM_DMA_ALLOC, str);
    return UWE_OK;
}

DEC_TEST(port_mem_dma_alloc_large)
{
    TEST_TRY_PARAM(TEST_PORT_MEM_DMA_ALLOC, "size = 10240");
    return UWE_OK;
}

DEC_TEST(port_mem_dma_free)
{
    int32_t repeat, i;
    READ_PARAM_INT_OPTIONAL("repeat", repeat, 100);
    for (i = 0; i < repeat; i++)
    {
	TEST_TRY_PARAM(TEST_PORT_MEM_DMA_ALLOC, params);
    }
    return UWE_OK;
}

typedef struct {
    void *vaddr;
    void *paddr;
    void *handle;
} dma_entry_t;

DEC_TEST(port_mem_dma_alloc_dummy)
{
    dma_entry_t empty;
    result_t rc;
    
    rc = jdma_alloc(0, 0, &empty.vaddr, &empty.paddr, 0, &empty.handle);
    if (rc)
    {
        DBG_E(DTESTS, ("TEST: Cannot alloc dma %d\n", rc));
        return rc;
    }

    jdma_free(empty.handle);
    return rc;
}

DEC_TEST(port_mem_dma_alloc_reuse)
{
    dma_entry_t a;
    dma_entry_t b;
    result_t rc;
    
    /* Alloc A */
    rc = jdma_alloc(200, 0, &a.vaddr, &a.paddr, 0, &a.handle);
    if (rc)
    {
        DBG_E(DTESTS, ("TEST: Cannot alloc dma %d\n", rc));
        return rc;
    }

    /* Free A */
    jdma_free(a.handle);

    /* Alloc again */
    rc = jdma_alloc(200, 0, &b.vaddr, &b.paddr, 0, &b.handle);
    if (rc)
    {
        DBG_E(DTESTS, ("TEST: Cannot alloc dma %d\n", rc));
        return rc;
    }

    /* Should get same */
    if ((b.vaddr != a.vaddr) || (b.paddr != a.paddr))
    {
        DBG_E(DTESTS, ("TEST: Did not get same block, reuse problem\n"));
        return UWE_TEST_FAILED;
    }

    /* Free it */
    jdma_free(b.handle);

    /* Alloc smaller, should still get the same buffer 
     * (We alloc up to X*2 the size )*/
    rc = jdma_alloc(150, 0, &b.vaddr, &b.paddr, 0, &b.handle);
    if (rc)
    {
        DBG_E(DTESTS, ("TEST: Cannot alloc dma %d\n", rc));
        return rc;
    }

    if ((b.vaddr != a.vaddr) || (b.paddr != a.paddr))
    {
        DBG_E(DTESTS, ("TEST: Did not get same block, reuse problem\n"));
        return UWE_INVAL;
    }

    jdma_free(b.handle);

    /* Alloc even smaller, should get different */
    rc = jdma_alloc(90, 0, &b.vaddr, &b.paddr, 0, &b.handle);
    if (rc)
    {
        DBG_E(DTESTS, ("TEST: Cannot alloc dma %d\n", rc));
        return rc;
    }

    if ((b.vaddr == a.vaddr) || (b.paddr == a.paddr))
    {
        DBG_E(DTESTS, ("TEST: Got the same block, reuse problem\n"));
        return UWE_INVAL;
    }

    jdma_free(b.handle);

    return UWE_OK;
}

DEC_TEST(port_mem_dma_alloc_page_boundry)
{
    uint32_t calc;
    result_t rc;
    dma_entry_t page;
    
    rc = jdma_alloc(PAGE_SIZE - 1, 0, &page.vaddr, &page.paddr, 
        M_PAGE_ALIGN, &page.handle);
    if (rc)
    {
        DBG_E(DTESTS, ("TEST: Cannot alloc dma %d\n", rc));
        return rc;
    }

    calc = (uint32_t)page.paddr;

    if ((calc / PAGE_SIZE) != ((calc + PAGE_SIZE - 1) / PAGE_SIZE))
    {
        DBG_E(DTESTS, ("TEST: Allocated buffer is not on page baundry\n"));
        return UWE_TEST_FAILED;
    }

    jdma_free(page.handle);
    
    return UWE_OK;
}

DEC_TEST(port_mem_dma_alloc_align_64)
{
    dma_entry_t b;
    uint32_t calc;
    result_t rc;
    
    rc = jdma_alloc(100, 64, &b.vaddr, &b.paddr, 0, &b.handle);
    if (rc)
    {
        DBG_E(DTESTS, ("TEST: Cannot alloc dma %d\n", rc));
        return rc;
    }

    calc = (uint32_t)b.paddr;
    if (calc % 64)
    {
        DBG_E(DTESTS, ("TEST: Bad alignment of allocated buffer\n"));
        return UWE_TEST_FAILED;
    }
    
    jdma_free(b.handle);

    return UWE_OK;
}

DEC_TEST(port_mem_dma_alloc_align_1024)
{
    dma_entry_t b;
    uint32_t calc;
    result_t rc;
    
    rc = jdma_alloc(500, 1024, &b.vaddr, &b.paddr, 0, &b.handle);
    if (rc)
    {
        DBG_E(DTESTS, ("TEST: Cannot alloc dma %d\n", rc));
        return rc;
    }

    calc = (uint32_t)b.paddr;
    if (calc % 1024)
    {
        DBG_E(DTESTS, ("TEST: Bad alignment of allocated buffer\n"));
        return UWE_INVAL;
    }

    jdma_free(b.handle);

    return UWE_OK;
}

DEC_TEST(port_mem_dma_alloc_cachable)
{
    result_t rc;
    dma_entry_t a;
    dma_entry_t b;

    rc = jdma_alloc(1000, 0, &a.vaddr, &a.paddr, 0, &a.handle);
    if (rc)
    {
        DBG_E(DTESTS, ("TEST: Cannot alloc dma %d\n", rc));
        return rc;
    }

    rc = jdma_alloc(1000, 0, &b.vaddr, &b.paddr, M_CACHABLE, &b.handle);
    if (rc)
    {
        DBG_E(DTESTS, ("TEST: Cannot alloc dma %d\n", rc));
        return rc;
    }

    /* Check to see that the two buffers we got are from different memory
     * regions (since one is CACHABLE and one not) */
#ifdef CONFIG_POOL_DMA_CACHABLE
    if ((((uint32_t)a.paddr) & 0x00003FFF) == 
        (((uint32_t)b.paddr) & 0x00003FFF))
    {
        DBG_E(DTESTS, ("TEST: Strange: Cachable and Non-Cachable buffers are "
            "from same region\n"));
        return UWE_TEST_FAILED;
    }
#endif

    jdma_free(a.handle);
    jdma_free(b.handle);

    return UWE_OK;
}

DEC_TEST(port_mem_suite)
{
    TEST_TRY(TEST_PORT_MEM_MALLOC);
    TEST_TRY(TEST_PORT_MEM_MALLOC_MZERO);
    TEST_TRY(TEST_PORT_MEM_MALLOC_LARGE);
    TEST_TRY(TEST_PORT_MEM_MALLOC_RAND);
    TEST_TRY(TEST_PORT_MEM_FREE);
    TEST_TRY(TEST_PORT_MEM_DMA_ALLOC);
    TEST_TRY(TEST_PORT_MEM_DMA_ALLOC_MZERO);
    TEST_TRY(TEST_PORT_MEM_DMA_ALLOC_LARGE);
    TEST_TRY(TEST_PORT_MEM_DMA_ALLOC_RAND);
    TEST_TRY(TEST_PORT_MEM_DMA_FREE);
    TEST_TRY(TEST_PORT_MEM_DMA_ALLOC_DUMMY);
    TEST_TRY(TEST_PORT_MEM_DMA_ALLOC_REUSE);
    TEST_TRY(TEST_PORT_MEM_DMA_ALLOC_PAGE_BOUNDRY);
    TEST_TRY(TEST_PORT_MEM_DMA_ALLOC_ALIGN_64);
    TEST_TRY(TEST_PORT_MEM_DMA_ALLOC_ALIGN_1024);
    TEST_TRY(TEST_PORT_MEM_DMA_ALLOC_CACHABLE);
    return UWE_OK;
}

