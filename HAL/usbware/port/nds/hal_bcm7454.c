/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include "hal_bcm7454.h"

/* Bus list */
static hal_bus_t *bus_list = NULL;

#ifdef DEBUG
char *hal_type_to_str(hal_bus_h bus_h)
{
    hal_bus_t *bus = (hal_bus_t *)bus_h;

    KASSERT(bus, ("Null parameter - bus_h\n"));

    return (bus->type == controller_type_uhci) ? "UHCI" :
        (bus->type == controller_type_ehci_local) ? "EHCI_LOCAL" :
        (bus->type == controller_type_ehci_pci) ? "EHCI_PCI" : 
        (bus->type == controller_type_ohci_local) ? "OHCI_LOCAL" : 
        (bus->type == controller_type_ohci_pci) ? "OHCI_PCI" : "Other";
}

void dump_bus_list(void)
{
    uint8_t ctrl_num;
    hal_bus_t *bus;

    os_printf("**************************************************\n");
    os_printf("                Bus list:                         \n");
    for (bus = bus_list, ctrl_num = 1; bus; bus = bus->next)
    {
        os_printf("Controller %d: type %s, IRQ %d, base address 0x%lx\n",
            ctrl_num++, hal_type_to_str(bus), bus->resources->rsrc.irq_num,
            bus->resources->next->rsrc.mem_addr);
    }
    os_printf("**************************************************\n");
}
#endif

/* Resource management */
#define BCM7454_MAX_CONTROLLERS  4

#define OK                         0
#define NOT_OK                     1
#define FEATURE_NOT_SUPPORTED      2
#define FEATURE_NOT_IMPLEMENTED    3
#define HARDWARE_RESTRICTION       4
#define PARAMETER_ERROR            5
#define NO_PID                     6
#define NO_SPACE                   7
#define INCOMPLETE_TRANSFER        8
#define NO_XCONNECTION             9
#define MAX_XCONNECTIONS_ASSIGNED 10
/* values 11..15 reserved for general use HDI_STATUS */
#define PORT_ERROR                 11
/* value 16 onwards for function specific HDI_STATUS */


HDI_STATUS result_t2hdi_status(result_t rc)
{
    switch (rc)
    {
    case UWE_OK:
        return OK;
        break;
    case UWE_NOMEM:
        return NO_SPACE;
        break;
    case UWE_INVAL:
        return PARAMETER_ERROR;
        break;
    case UWE_NOTSUP:
        return FEATURE_NOT_SUPPORTED;
        break;
    default:
        return PARAMETER_ERROR;
    }
}

HDI_STATUS MHCMWUAL_JungoCORESetUSBHostController(DEVICE_NO device_no,
    HDI_USBHC_TYPE hc_type, ULONG *reg_address_p)
{
    result_t rc = UWE_OK;
    uint16_t controller_type;
    uint32_t i=0;

    MHCMW_CoreDebug("<%s %d> USB CORESetUSBHostController Called and HCI=%d and reg_address_p=oX%X", __FILE__, __LINE__,hc_type,reg_address_p);

    /*For taking the register dump from the base address given by the HDI*/    

#if 0
    for (i=0;i<100;i++)    
     printf("\t 0X%X",((char *)reg_address_p)[i]);
#endif

    if (device_no >= BCM7454_MAX_CONTROLLERS)
    {
        rc = UWE_NOTSUP;
        DBG_E(DPORT_HAL, ("CORESetUSBHostController failed, Max controllers "
            "acceeded\n"));
        goto Exit;
    }

    switch (hc_type)
    {
    #ifdef CONFIG_OHCI
        case HDI_USBHC_OHCI:
            # ifndef CONFIG_BUS_PCI
                controller_type = controller_type_ohci_local;
            # else
                controller_type = controller_type_ohci_pci;
            # endif
        break;
    #endif
    
    #ifdef CONFIG_EHCI
        case HDI_USBHC_EHCI:
             # ifndef CONFIG_BUS_PCI
                controller_type = controller_type_ehci_local;
             # else
                controller_type = controller_type_ehci_pci;
             # endif
         break;
    #endif

    #ifdef CONFIG_UHCI
        case HDI_USBHC_UHCI:
           controller_type = controller_type_uhci;
        break;
    #endif
    default:
        rc = UWE_INVAL;
        goto Exit;
    }
    rc = hal_add_new_controller(device_no, controller_type, 
        (uint32_t)reg_address_p);

Exit:

    return result_t2hdi_status(rc);



}

static struct {
    hal_bus_resource_t reg_res;
    hal_bus_resource_t irq_res;
    hal_bus_t bus;
} controllers[BCM7454_MAX_CONTROLLERS] = { 0 };

static curr_idx = 0;

result_t hal_add_new_controller(uint8_t device_no, uint16_t type, 
    uint32_t base_address)
{



    result_t rc=UWE_OK;
    hal_bus_resource_t *reg_res;
    hal_bus_resource_t *irq_res;
    hal_bus_t *bus;


    if (curr_idx >= BCM7454_MAX_CONTROLLERS)
    {
        MHCMW_CoreDebug("HAL: Cannot add more than %u controllers");
        DBG_E(DPORT_HAL, ("HAL: Cannot add more than %u controllers\n",
            BCM7454_MAX_CONTROLLERS));
        rc = UWE_NOMEM;
        goto Exit;
    }

    reg_res = &controllers[curr_idx].reg_res;
    irq_res = &controllers[curr_idx].irq_res;
    bus = &controllers[curr_idx].bus;

    memset(&controllers[curr_idx], 0, sizeof(controllers[curr_idx]));

    /* Fill in the bus resources */
    reg_res->type = HAL_RES_REG;
    reg_res->rsrc.mem_addr = base_address;
    reg_res->bus = bus;
    reg_res->isr_func = NULL;
    reg_res->isr_arg = NULL;

    irq_res->type = HAL_RES_IRQ;
    irq_res->rsrc.irq_num= BCM7454_IRQ_NUM_0;
    irq_res->next = reg_res;
    irq_res->bus = bus;
    irq_res->isr_func = NULL;
    irq_res->isr_arg = NULL;

    bus->resources = irq_res;
    bus->type = type;
    bus->device_no = device_no;

    /* Add the new bus to list */
    if (!bus_list)
    {
        bus_list = bus;
    }
    else
    {
        bus->next = bus_list;
        bus_list = bus;
    }

    /* All is fine */
    curr_idx++;

Exit:
    return rc;
}

hal_bus_resource_h hal_alloc_resource(hal_bus_h bus_h, hal_resource_type_t type,
    int_t id)
{
    hal_bus_t *bus = (hal_bus_t *)bus_h;
    hal_bus_resource_t *r = NULL;

    OS_ASSERT(bus, ("HAL: bus is NULL"));
    
    for (r = bus->resources; r; r = r->next)
    {
	if (r->type == type && r->id == id)
	    break;
    }
    
    return r;
}

void hal_release_resource(hal_bus_h bus_h, hal_bus_resource_h res_h)
{
}

/* Interrupt management */
static void hal_interrupt_handler(DEVICE_NO device_no)
{
    hal_bus_t *bus = NULL;

    for (bus = bus_list; bus; bus = bus->next)
    {
        if (bus->device_no == device_no)
            break;
    }

    if (bus)
    {
        hal_bus_resource_t *res;
        for (res = bus->resources; res; res = res->next)
        {
            if (res->type == HAL_RES_IRQ && res->isr_func)
                res->isr_func(res->isr_arg);
        }
    }
}

result_t hal_interrupt_setup(hal_bus_resource_h res_h,
    isr_callback_t isr_func, void *isr_arg)
{
    result_t rc = UWE_OK;
    HDI_STATUS stat;
    hal_bus_resource_t *res = (hal_bus_resource_t *)res_h;
    hal_bus_t *bus;
    DECLARE_FNAME("hal_interrupt_setup");

    KASSERT(res_h, ("%s: Null resource!!!\n", fname));
    KASSERT(isr_func, ("%s: Null ISR handler!!!\n", fname));

    if (res->isr_func)
    {
        DBG_E(DPORT_HAL, ("%s: resource %p - ISR handler already registered"
            "\n", fname, res));
        rc = UWE_PERM;
        goto Exit;
    }

    bus = res->bus;
    stat = HDIInitUSBHostController(bus->device_no, hal_interrupt_handler);
    if (stat)
    {
	DBG_E(DPORT_HAL, ("HAL: Setup interrupt returned %d\n", stat));
	rc = UWE_INVAL;
    }

    res->isr_func = isr_func;
    res->isr_arg = isr_arg;

Exit:
    return rc;
}

result_t hal_interrupt_teardown(hal_bus_resource_h res_h)
{
    hal_bus_resource_t *res = (hal_bus_resource_t *)res_h;

    if (!res->isr_func)
    {
        DBG_E(DPORT_HAL, ("HAL: interrupt handler not found\n"));
        return UWE_INVAL;
    }

    res->isr_func = NULL;
    res->isr_arg = NULL;

    return UWE_OK;
}

/* Register space access */

uint8_t hal_reg_read_1(hal_bus_resource_h res_h, uint32_t offset)
{
    hal_bus_resource_t *reg_res = (hal_bus_resource_t *)res_h;
    volatile uint8_t *addr;

    KASSERT(reg_res, ("Null bus resource!!!\n"));
    KASSERT(reg_res->type == HAL_RES_REG, ("Invalid bus resource!!!\n"));

    addr = (uint8_t *)reg_res->rsrc.mem_addr + offset;
    DBG_X(DPORT_HAL, ("HAL1: Reading from address %ld value %ld\n", addr, 
        *addr));

    return *addr;
}

uint16_t hal_reg_read_2(hal_bus_resource_h res_h, uint32_t offset)
{
    hal_bus_resource_t *reg_res = (hal_bus_resource_t *)res_h;
    volatile uint16_t *addr;

    KASSERT(reg_res, ("Null bus resource!!!\n"));
    KASSERT(reg_res->type == HAL_RES_REG, ("Invalid bus resource!!!\n"));

    addr = (uint16_t *)((uint8_t *)reg_res->rsrc.mem_addr + offset);
    DBG_X(DPORT_HAL, ("HAL2: Reading from address %ld value %ld\n", addr, 
        *addr));

    return *addr;
}

uint32_t hal_reg_read_4(hal_bus_resource_h res_h, uint32_t offset)
{
    hal_bus_resource_t *reg_res = (hal_bus_resource_t *)res_h;
    volatile uint32_t *addr;

    KASSERT(reg_res, ("Null bus resource!!!\n"));
    KASSERT(reg_res->type == HAL_RES_REG, ("Invalid bus resource!!!\n"));

    addr = (uint32_t *)((uint8_t *)reg_res->rsrc.mem_addr + offset);

    DBG_X(DPORT_HAL, ("HAL: Reading from address %ld value %ld\n", addr, 
        *addr));

    return *addr;
}

void hal_reg_write_1(hal_bus_resource_h res_h, uint32_t offset, uint8_t value)
{
    hal_bus_resource_t *reg_res = (hal_bus_resource_t *)res_h;
    volatile uint8_t *addr;

    KASSERT(reg_res, ("Null bus resource!!!\n"));
    KASSERT(reg_res->type == HAL_RES_REG, ("Invalid bus resource!!!\n"));

    addr = (uint8_t *)((uint8_t *)reg_res->rsrc.mem_addr + offset);
    DBG_X(DPORT_HAL, ("HAL1: writing to address %ld value %ld\n", addr, 
        value));
    
    *addr = value;
}

void hal_reg_write_2(hal_bus_resource_h res_h, uint32_t offset, uint16_t value)
{
    hal_bus_resource_t *reg_res = (hal_bus_resource_t *)res_h;
    volatile uint16_t *addr;

    KASSERT(reg_res, ("Null bus resource!!!\n"));
    KASSERT(reg_res->type == HAL_RES_REG, ("Invalid bus resource!!!\n"));

    addr = (uint16_t *)((uint8_t *)reg_res->rsrc.mem_addr + offset);
    DBG_X(DPORT_HAL, ("HAL2: writing to address %ld value %ld\n", addr, 
        value));
    
    *addr = value;
}

void hal_reg_write_4(hal_bus_resource_h res_h, uint32_t offset, uint32_t value)
{
    hal_bus_resource_t *reg_res = (hal_bus_resource_t *)res_h;
    volatile uint32_t *addr;

    KASSERT(reg_res, ("Null bus resource!!!\n"));
    KASSERT(reg_res->type == HAL_RES_REG, ("Invalid bus resource!!!\n"));

    addr = (uint32_t *)((uint8_t *)reg_res->rsrc.mem_addr + offset);
    DBG_X(DPORT_HAL, ("HAL: writing to address %ld value %ld\n", addr, 
        value));
    
    *addr = value;
}

/* DMA Channels, Memory */

result_t hal_dma_alloc_channel(hal_bus_resource_h res_h, uint8_t is_rx, 
    hal_dma_channel_h *dma_channel_h)
{
    NOT_IMPLEMENTED("hal_dma_alloc_channel");
    return UWE_OK;
}

void hal_dma_free_channel(hal_bus_resource_h res_h, 
    hal_dma_channel_h dma_channel_h)
{
    NOT_IMPLEMENTED("hal_dma_free_channel");
}

result_t hal_dma_start_transfer(hal_bus_resource_h res_h, 
    hal_dma_channel_h dma_channel_h,
    phys_addr cpu_addr, phys_addr usb_addr, uint32_t size,
    void (*callback)(void *), void *arg)
{
    NOT_IMPLEMENTED("hal_dma_start_transfer");
    return UWE_OK;
}

uint32_t hal_dma_stop_transfer(hal_bus_resource_h res_h, 
    hal_dma_channel_h dma_channel_h)
{
    NOT_IMPLEMENTED("hal_dma_stop_transfer");
    return 0;
}

result_t hal_dma_alloc_memory(uint32_t size,
	void **vaddr, void **paddr, uint16_t flags, void **cookie)
{
    HDI_STATUS stat;

    stat = HDIGetNonCachedRam(vaddr, paddr, size);
    if (stat != OK)
    {
        DBG_E(DPORT_HAL, ("HAL: Failed to allocate DMA buffer [size %ld]\n", 
            size));
        return UWE_NOMEM;
    }

#ifdef HUV01MS
    /* TODO check how to get phys addr (HDIGetNonCachedRam doesn't update it) */
    *paddr = *vaddr;
#endif

    DBG_X(DPORT_HAL, ("Allocated DMA memory, size %ld, virt 0x%p, phys "
        "0x%p", size, *vaddr, *paddr));

    if (flags & M_ZERO)
        os_memset(*vaddr, 0, size);

    /* we use vaddr for freeing the allocated memory */
    *cookie = *vaddr;

    return UWE_OK;
}

void hal_dma_free_memory(void *cookie)
{
    HDI_STATUS stat;

    stat = HDIFreeNonCachedRam(cookie);
    DBG_IF(stat != OK)
        DBG_E(DPORT_HAL, ("Failed freeing DMA memory\n"));
}

/* Connection tree management */

hal_bus_h hal_get_child(hal_bus_h bus_h, hal_child_type_t type, uint8_t port)
{
    return NULL;
}

int_t hal_get_controller_id(hal_bus_h bus_h)
{
    hal_bus_t *bus = (hal_bus_t *)bus_h;

    return bus->type;
}

/* HW initialization */

result_t hal_init(void)
{
    hal_bus_t *bus;
    result_t rc;
    DECLARE_FNAME("hal_init");

    DBG_V(DPORT_HAL, ("%s: Entered\n", fname));

    if (!bus_list)
    {
        DBG_E(DPORT_HAL, ("%s: Bus list is empty, no controller to add\n", 
            fname));
        rc = UWE_NXIO;
        goto Exit;
    }

    DBG_RUN(DPORT_HAL, DL_INFO, dump_bus_list());

    for (bus = bus_list; bus; bus = bus->next)
    {
        DBG_V(DPORT_HAL, ("%s: Adding controller %d [%s], bus %p\n", fname, 
            hal_get_controller_id(bus), hal_type_to_str(bus), bus));

        rc = os_controller_add(bus, hal_get_controller_id(bus),
            &bus->controller_h);
        if (rc != UWE_OK)
        {
            DBG_E(DPORT_HAL, ("%s: Failed to add controller %p type %d\n", 
                fname, bus, bus->type));
            goto Exit;
        }
    }

Exit:
    if (rc)
        hal_uninit();

    return rc;
}

void hal_uninit(void)
{
    hal_bus_t *bus;

    while (bus_list)
    {
        bus = bus_list;
        bus_list = bus->next;

        if (bus->controller_h)
        {
            os_controller_remove(bus->controller_h);
            bus->controller_h = NULL;
        }
    }

    curr_idx = 0;
    bus_list = NULL;
}

