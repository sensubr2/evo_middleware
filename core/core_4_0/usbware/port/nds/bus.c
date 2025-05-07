/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include "includes.h"
#include "hal.h"

/* Global context */
uint8_t             curr_ctx;

typedef struct os_intr_softc {
    interrupt_handler       isr_func;
    void                    *isr_arg;
    jthread_func            dsr_func;
    void                    *dsr_arg;
    bool_t                  call_dsr;
    struct os_intr_softc    *next;
} os_intr_softc_t;

struct os_bus_resource {
    os_resource_type_t  type;
    hal_bus_resource_h  hal_res_h;
    void                *ctx;
};

int_t in_intr = 0;

#ifdef CONFIG_THREAD_DSR
static void             *dsr_sem = NULL;
static os_intr_softc_t  *intr_sc_list = NULL;
static bool_t           dsr_thread_running = 0;

static void os_generic_dsr(void *arg)
{
    os_intr_softc_t *intr_h;

    dsr_thread_running = 1;

    while (dsr_thread_running)
    {
        X_NDS_OS_RequestSemaphore(dsr_sem);

        jsafe_enter();

        /* Woke up - Call DSR */
        for (intr_h = intr_sc_list; intr_h; intr_h = intr_h->next)
        {
            if (!intr_h->call_dsr)
                continue;

            intr_h->call_dsr = 0;
            intr_h->dsr_func(intr_h->dsr_arg);
        }

        jsafe_leave();
    }
}
#endif

static isr_result_t os_bus_intr_handler(void *arg)
{
    int_t rc;
    os_intr_softc_t *intr_sc = (os_intr_softc_t *)arg;

    in_intr ++;
    rc = intr_sc->isr_func(intr_sc->isr_arg);
    in_intr --;

    if (rc == ISR_CALL_SOFT_INTR && intr_sc->dsr_func)
    {
#ifdef CONFIG_THREAD_DSR
        intr_sc->call_dsr = 1;
        X_NDS_OS_ReleaseSemaphore(dsr_sem);
#else
        intr_sc->dsr_func(intr_sc->dsr_arg);
#endif
    }

    return rc == ISR_NOT_RECOGNIZED ? HAL_ISR_UNKNOWN : HAL_ISR_HANDLED;
}

/* Setup interrupt handler function for an interrupt resource */

result_t os_interrupt_setup(os_bus_resource_h res, 
    interrupt_handler isr_func, void *isr_arg,
    jthread_func dsr_func, void *dsr_arg)
{
    result_t rc = UWE_OK;
    struct os_bus_resource *tres = (struct os_bus_resource *)res;
    os_intr_softc_t *intr_sc;

    if (!tres)
    {
        DBG_E(DPORT_BUS, ("PORT: Invalid resource\n"));
        rc = UWE_INVAL;
        goto Error;
    }

    if (tres->type != HAL_RES_IRQ)
    {
        DBG_E(DPORT_BUS, ("PORT: Not an interrupt resource\n"));
        rc = UWE_INVAL;
        goto Error;
    }

    if (tres->ctx)
    {
        DBG_E(DPORT_BUS, ("PORT: Resource busy\n"));
        rc = UWE_INVAL;
        goto Error;
    }

    intr_sc = (os_intr_softc_t *)jmalloc(sizeof(*intr_sc), M_ZERO);
    if (!intr_sc)
    {
        DBG_E(DPORT_BUS, ("PORT: Can not allocate interrupt context\n"));
        rc = UWE_NOMEM;
        goto Error;
    }

    intr_sc->isr_func = isr_func;
    intr_sc->isr_arg = isr_arg;
    
    intr_sc->dsr_func = dsr_func;
    intr_sc->dsr_arg = dsr_arg;
#ifdef CONFIG_THREAD_DSR
    intr_sc->next = intr_sc_list;
    intr_sc_list = intr_sc;
#endif
    
    rc = hal_interrupt_setup((hal_bus_resource_h)tres->hal_res_h, 
        os_bus_intr_handler, intr_sc);
    
    if (rc)
    {
        DBG_E(DPORT_BUS, ("PORT: Setup interrupt returned %d\n", rc));
        goto Error;
    }

    tres->ctx = intr_sc;

    return UWE_OK;

Error:
    if (intr_sc)
        jfree(intr_sc);

    return rc;
}

/* Remove interrupt handler */

result_t os_interrupt_teardown(os_bus_resource_h res)
{
    result_t rc = UWE_OK;
    struct os_bus_resource *tres = (struct os_bus_resource *)res;

    if (!tres)
    {
        DBG_E(DPORT_BUS, ("PORT: Invalid resource\n"));
        return UWE_INVAL;
    }

    if (tres->type != HAL_RES_IRQ)
    {
        DBG_E(DPORT_BUS, ("PORT: Not an interrupt resource\n"));
        return UWE_INVAL;
    }

    if (!tres->ctx)
    {
        DBG_E(DPORT_BUS, ("PORT: Interrupt was not set\n"));
        return UWE_INVAL;
    }

    rc = hal_interrupt_teardown(tres->hal_res_h);
    DBG_IF(rc)
    DBG_E(DPORT_BUS, ("PORT: Teardown interrupt returned %d\n", rc));

    DBG_I(DPORT_BUS, ("PORT: freeing intr_sc 0x%p\n", tres->ctx));
    jfree(tres->ctx);
    tres->ctx = NULL;

    return rc;
}

/* Discover all controllers on bus and call add_generic_controler for each */

result_t os_hw_init(void)
{
     result_t rc;
        DECLARE_FNAME("os_hw_init");

    curr_ctx = NORMAL_CONTEXT;

    DBG_V(DPORT_BUS, ("%s: Starting BUS init\n", fname));

#ifdef CONFIG_THREAD_DSR
    {
        int_t nds_rc;
        uint32_t thread_h;

    /* Create DSR semaphore */

        nds_rc = X_NDS_OS_CreateSemaphore(&dsr_sem, 0);

        if (nds_rc != X_NDS_OS_STATUS_OK)
    {
        DBG_E(DPORT_BUS, ("%s: Failed to create DSR thread semaphore\n",
            fname));

        rc = UWE_INVAL;
        goto Error;
    }

    /* Create DSR thread */
  
        nds_rc = X_NDS_OS_CreateProcess("jthread", os_generic_dsr,
        CONFIG_THREAD_DSR_PRIORITY, CONFIG_THREAD_DSR_STACK_SIZE,
            DEFAULT_THREAD_QUEUE_SIZE, DEFAULT_THREAD_QUEUE_ITEM_SIZE,
            (unsigned long *)&thread_h);

        if (nds_rc != X_NDS_OS_STATUS_OK)
    {
        DBG_E(DPORT_BUS, ("%s: Failed to create DSR thread [%d], prio %d\n", 
            fname, nds_rc, CONFIG_THREAD_DSR_PRIORITY));

        rc = UWE_INVAL;
        goto Error;
    }
    }
#endif

    /* Call HAL init */
    rc = hal_init();
    if (rc)
    {
        DBG_E(DPORT_BUS, ("%s: Error (%d) Can not initialize HAL\n", fname,
            rc));

        goto Error;
    }

    DBG_V(DPORT_BUS, ("%s: OK\n", fname));

    return UWE_OK;

Error:
    os_hw_uninit();
    return rc;
}

/* Remove all controllers, call del_generic_controller for each */

void os_hw_uninit(void)
{   
    hal_uninit();

#ifdef CONFIG_THREAD_DSR
    if (dsr_sem)
    {
        dsr_thread_running = 0;
        X_NDS_OS_ReleaseSemaphore(dsr_sem);
        /* TODO: Destroy actual NDS semaphore when api available */
    }
#endif
}

/* Find a particular type of resource on the bus */

os_bus_resource_h os_bus_alloc_resource(os_bus_h bus, 
    os_resource_type_t type, int_t id)
{
    hal_resource_type_t hrt;
    hal_bus_resource_h hal_r = NULL;
    struct os_bus_resource *r = NULL;

    OS_ASSERT(bus, ("PORT: bus is NULL"));

    switch(type)
    {
    case SYS_RES_IRQ:
        hrt = HAL_RES_IRQ;
        break;

    case SYS_RES_IOPORT:
    case SYS_RES_MEMORY:
        hrt = HAL_RES_REG;
        break;

    case SYS_RES_DMA:
        hrt = HAL_RES_DMA;
        break;

    default:
        DBG_E(DPORT_BUS, ("PORT: Unknown resource type %d\n", type));
        return NULL;
    }

    hal_r = hal_alloc_resource((hal_bus_h)bus, hrt, id);
    if (!hal_r)
    {
        DBG_E(DPORT_BUS, ("PORT: Resource not found. type %d, rid=0x%x\n", 
            type, id));
        return NULL;
    }

    r = (struct os_bus_resource *)jmalloc(sizeof(*r), M_ZERO);
    if (!r)
    {
        DBG_E(DPORT_BUS, ("PORT: Memory allocation error\n"));
        return NULL;
    }

    r->type = type;
    r->hal_res_h = hal_r;
    
    return r;
}

/* Release resource handler */

void os_bus_release_resource(os_bus_h bus, os_bus_resource_h res)
{
    struct os_bus_resource *tres = (struct os_bus_resource *)res;

    if (!tres)
    {
        DBG_E(DPORT_BUS, ("PORT: Unallocated resource\n"));
        return;
    }

    if (tres->ctx)
    {
        DBG_E(DPORT_BUS, ("PORT: Resource busy\n"));
        return;
    }

    if (tres->hal_res_h)
        hal_release_resource((hal_bus_h)bus, tres->hal_res_h);

    jfree(res);
}

/* Read a Byte from the resource */

uint8_t os_bus_space_read_1(os_bus_resource_h res, uint32_t offset)
{
    struct os_bus_resource *tres = (struct os_bus_resource *)res;

    return hal_reg_read_1(tres->hal_res_h, offset);
}

/* Read a Word from the resource */

uint16_t os_bus_space_read_2(os_bus_resource_h res, uint32_t offset)
{
    struct os_bus_resource *tres = (struct os_bus_resource *)res;

    return hal_reg_read_2(tres->hal_res_h, offset);
}

/* Read a DWord from the resource */

uint32_t os_bus_space_read_4(os_bus_resource_h res, uint32_t offset)
{
    struct os_bus_resource *tres = (struct os_bus_resource *)res;

    return hal_reg_read_4(tres->hal_res_h, offset);
}

/* Write a Byte to the resource */

void os_bus_space_write_1(os_bus_resource_h res, uint32_t offset,
    uint8_t value)
{
    struct os_bus_resource *tres = (struct os_bus_resource *)res;

    hal_reg_write_1(tres->hal_res_h, offset, value);
}

/* Write a Word to the resource */

void os_bus_space_write_2(os_bus_resource_h res, uint32_t offset, 
    uint16_t value)
{
    struct os_bus_resource *tres = (struct os_bus_resource *)res;

    hal_reg_write_2(tres->hal_res_h, offset, value);
}

/* Write a DWord to the resource */

void os_bus_space_write_4(os_bus_resource_h res, uint32_t offset, 
    uint32_t value)
{
    struct os_bus_resource *tres = (struct os_bus_resource *)res;

    hal_reg_write_4(tres->hal_res_h, offset, value);
}

/* DMA Channels */

result_t os_bus_dma_channel_alloc(os_bus_resource_h res, uint8_t is_rx, 
    os_bus_dma_channel_h *dma_channel, void *ep_ctx)
{
    struct os_bus_resource *tres = (struct os_bus_resource *)res;

    return hal_dma_alloc_channel(tres->hal_res_h, is_rx,
        (hal_dma_channel_h *)dma_channel);
}

void os_bus_dma_channel_free(os_bus_resource_h res,
    os_bus_dma_channel_h dma_channel)
{
    struct os_bus_resource *tres = (struct os_bus_resource *)res;

    hal_dma_free_channel(tres->hal_res_h,
        (hal_dma_channel_h)dma_channel);
}

result_t os_bus_dma_start_transfer(os_bus_resource_h res,
    os_bus_dma_channel_h dma_channel, phys_addr cpu_addr, phys_addr usb_addr, 
    uint32_t size, void (*callback)(void *), void *arg)
{
    struct os_bus_resource *tres = (struct os_bus_resource *)res;

    return hal_dma_start_transfer(tres->hal_res_h,
        (hal_dma_channel_h)dma_channel, cpu_addr, usb_addr, size, callback, 
        arg);
}

uint32_t os_bus_dma_stop_transfer(os_bus_resource_h res,
    os_bus_dma_channel_h dma_channel)
{
    struct os_bus_resource *tres = (struct os_bus_resource *)res;

    return hal_dma_stop_transfer(tres->hal_res_h,
        (hal_dma_channel_h)dma_channel);
}

/* Connection tree management */

os_bus_h os_bus_get_transceiver(os_bus_h bus, int_t id)
{
    return (hal_bus_h)hal_get_child((hal_bus_h)bus,
        HAL_CONTROLLER_TRANSCEIVER, id);
}

int_t os_bus_get_controller_id(os_bus_h bus)
{
    return hal_get_controller_id((hal_bus_h)bus);
}

/* Get notifications about bus state changes */

result_t os_notify(jevent_t event, void *param)
{
    return UWE_OK;
}

result_t os_controller_add(hal_bus_h bus, int_t id, os_controller_h *handle)
{
    return add_generic_controller(bus, id, handle);
}

result_t os_controller_remove(os_controller_h handle)
{
    return del_generic_controller(handle);
}

