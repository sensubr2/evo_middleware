/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include "includes.h"
#include "uw_debug.h"

#ifdef CONFIG_ST5528

#include <type.h>
#include <ucos.h>
#include <coretask.h>

void USBTask(void *pdata)
{
    UBYTE err;

    /* Wait for the CORE to come up before making any calls into it */
    OSSemPend(task_sync_sem, 0u,  &err);
    OSSemPost(task_sync_sem);
    
#ifdef _ICC
    debugmessage("Starting USB Stack...\n");
#endif

    ustack_entry_point();

    for (;;)
        OSTimeDly((USHORT)1000); /* sleep as long as possible */ 
}

#endif

#if defined(CONFIG_CDC_ACM_DEV) || defined(CONFIG_TEST_ACM)
#include <acm_dev.h>
#endif

#if defined(CONFIG_MEMPOOL_EXTERN)
uint8_t *_mempool = NULL;
#endif
#if defined(CONFIG_POOL_DMA)
static void *dmapool_cookie = NULL;
#endif

/* Initialize MEMPOOL */
#if defined(CONFIG_MEMPOOL_EXTERN)
static result_t init_mempool(uw_args_t *args)
{
    _mempool = os_malloc(CONFIG_MEMPOOL_SIZE, M_ZERO);
    if (!_mempool)
    {
        DBG_E(DPORT_INIT, ("init_mempool: failed to allocate mempool\n"));
        return UWE_NOMEM;
    }

    DBG_I(DPORT_INIT, ("init_mempool: allocated %u bytes for mempool at "
        "0x%p\n", CONFIG_MEMPOOL_SIZE, _mempool));

    args->mem_buf = _mempool;
    args->mem_buf_size = CONFIG_MEMPOOL_SIZE;
    return UWE_OK;
}

static void free_mempool()
{
    if (_mempool)
    {
        os_free(_mempool);
        _mempool = NULL;
    }
}
#endif

#if defined(CONFIG_POOL_DMA)
static result_t init_dmapool(uw_args_t *args)
{
    result_t rc;
    void *dmapool_vaddr = NULL;
    void *dmapool_paddr = NULL;

    rc = os_dma_alloc(CONFIG_DMAPOOL_SIZE, &dmapool_vaddr, &dmapool_paddr,
        M_ZERO, &dmapool_cookie);
    if (rc)
    {
        DBG_E(DPORT_INIT, ("init_dmapool: failed to allocate DMA mempool\n"));
        return rc;
    }

    DBG_I(DPORT_INIT, ("init_dmapool: allocated %u bytes for DMA pool at 0x%p"
        " [paddr=0x%08X]\n", CONFIG_DMAPOOL_SIZE, dmapool_vaddr,
        dmapool_paddr));

    args->dma_vbuf = dmapool_vaddr;
    args->dma_pbuf = dmapool_paddr;
    args->dma_buf_size = CONFIG_DMAPOOL_SIZE;
    return UWE_OK;
}

static void free_dmapool()
{
    if (dmapool_cookie)
    {
        os_dma_free(dmapool_cookie);
        dmapool_cookie = NULL;
    }
}

#endif

/* Entry point to load the stack (for example: main()) */
int ustack_entry_point(void)
{
    result_t rc = UWE_OK;
    uw_args_t *uw_args;

    curr_ctx = NORMAL_CONTEXT;
    
#ifdef DEBUG
        debug_init();
#endif

    DBG_I(DPORT_INIT, ("Entry: Stack starting...\n"));
    uw_args = get_uw_args();

#if defined(CONFIG_MEMPOOL_EXTERN)
    rc = init_mempool(uw_args);
    if (rc)
        goto Error;
#endif
#if defined(CONFIG_POOL_DMA)
    rc = init_dmapool(uw_args);
    if (rc)
        goto Error;
#endif

    rc = os_sync_init();
    if (rc)
    {
        DBG_E(DPORT_INIT, ("Entry: Error initializing synchronization "
            "layer %d\n", rc));
        goto Error;
    }

    rc = jstart_stack(uw_args);
    if (rc)
    {
        DBG_E(DPORT_INIT, ("Entry: Error initializing the usb stack %d\n", rc));
        goto Error;
    }

    DBG_I(DPORT_INIT, ("Entry: Usb Stack started\n"));
    
    return 0;

Error:
    os_sync_uninit();

#if defined(CONFIG_MEMPOOL_EXTERN)
    free_mempool();
#endif
#if defined(CONFIG_POOL_DMA)
    free_dmapool();
#endif

    return -1;
}

/* Stack unload */
void ustack_exit_point(void)
{
    jstop_stack();

    os_sync_uninit();

#if defined(CONFIG_MEMPOOL_EXTERN)
    free_mempool();
#endif
#if defined(CONFIG_POOL_DMA)
    free_dmapool();
#endif
}

#define INIT_BLOCK_DEVICE       0x1
#define INIT_NET_DEV            0x2
#define INIT_ACM_DEV            0x4

static uint8_t init_done;

result_t os_port_init(void)
{
    result_t rc = UWE_OK;
    
    init_done = 0;

#ifdef CONFIG_XTVFS
    rc = block_dev_init();
    if (rc)
        goto Error;
    init_done |= INIT_BLOCK_DEVICE;
#endif

#ifdef CONFIG_PORT_NET_DEV
    rc = net_dev_init();
    if (rc)
        goto Error;
    init_done |= INIT_NET_DEV;
#endif

#if defined(CONFIG_CDC_ACM_DEV) || defined(CONFIG_TEST_ACM)
    rc = acm_dev_init();
    if (rc)
        goto Error;
    init_done |= INIT_ACM_DEV;
#endif
    
    if (rc)
        goto Error;

    return UWE_OK;
    
Error:
    os_port_uninit();
    return rc;
}

void os_port_uninit(void)
{
    if (!init_done)
        return;

#ifdef CONFIG_XTVFS
    if (init_done & INIT_BLOCK_DEVICE)
    {
        block_dev_uninit();
        init_done &= ~INIT_BLOCK_DEVICE;
    }
#endif

#if defined CONFIG_PORT_NET_DEV
    if (init_done & INIT_NET_DEV)
    {
        net_dev_uninit();
        init_done &= ~INIT_NET_DEV;
    }
#endif

#if defined(CONFIG_CDC_ACM_DEV) || defined(CONFIG_TEST_ACM)
    if (init_done & INIT_ACM_DEV)
    {
        acm_dev_uninit();
        init_done &= ~INIT_ACM_DEV;
    }
#endif
}
