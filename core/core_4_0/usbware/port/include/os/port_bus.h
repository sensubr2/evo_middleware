/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _PORT_BUS_
#define _PORT_BUS_

result_t os_interrupt_setup(os_bus_resource_h res, 
    interrupt_handler isr_func, void *isr_arg,
    jthread_func dsr_func, void *dsr_arg);

result_t os_interrupt_teardown(os_bus_resource_h res);

result_t os_hw_init(void);
void os_hw_uninit(void);

typedef enum {
    SYS_RES_IRQ  = 1,   /* interrupt lines */
    SYS_RES_MEMORY,     /* i/o memory */
    SYS_RES_IOPORT,     /* i/o ports */
    SYS_RES_DMA         /* DMA Controller */
} os_resource_type_t;

os_bus_resource_h os_bus_alloc_resource(os_bus_h bus, 
    os_resource_type_t type, int_t id);
void os_bus_release_resource(os_bus_h bus, os_bus_resource_h res);

uint8_t  os_bus_space_read_1(os_bus_resource_h res, uint32_t offset);
uint16_t os_bus_space_read_2(os_bus_resource_h res, uint32_t offset);
uint32_t os_bus_space_read_4(os_bus_resource_h res, uint32_t offset);

void os_bus_space_write_1(os_bus_resource_h res, uint32_t offset,
    uint8_t value);
void os_bus_space_write_2(os_bus_resource_h res, uint32_t offset, 
    uint16_t value);
void os_bus_space_write_4(os_bus_resource_h res, uint32_t offset, 
    uint32_t value);

typedef void *os_bus_dma_channel_h;

result_t os_bus_dma_channel_alloc(os_bus_resource_h res, uint8_t is_rx, 
    os_bus_dma_channel_h *dma_channel, void *ep_ctx);
void os_bus_dma_channel_free(os_bus_resource_h res,
	os_bus_dma_channel_h dma_channel);
result_t os_bus_dma_start_transfer(os_bus_resource_h res,
    os_bus_dma_channel_h dma_channel,
    phys_addr cpu_addr, phys_addr usb_addr, uint32_t size,
    void (*callback)(void *), void *arg);
uint32_t os_bus_dma_stop_transfer(os_bus_resource_h res,
    os_bus_dma_channel_h dma_channel);

os_bus_h os_bus_get_transceiver(os_bus_h bus, int_t id);
int_t os_bus_get_controller_id(os_bus_h bus);

typedef enum {
#ifdef CONFIG_JSLAVE
    NOTIFY_DEVICE_CONNECT       = 0,
    NOTIFY_DEVICE_DISCONNECT,
    NOTIFY_DEVICE_SUSPEND,
    NOTIFY_DEVICE_RESUME,
    NOTIFY_DEVICE_RESUME_COMPLETED,
    NOTIFY_DEVICE_REMOTE_WAKEUP,
    NOTIFY_DEVICE_CONFIGURED,
    NOTIFY_DEVICE_UNCONFIGURED,
#endif
    
#ifdef CONFIG_JHOST 
    NOTIFY_HOST_CONNECT         = 50,
    NOTIFY_HOST_SUSPEND,
    NOTIFY_HOST_RESUME,
#endif

#ifdef CONFIG_JOTG
    NOTIFY_OTG_IDLE             = 100,
    NOTIFY_OTG_BUSY, 
#endif

    NOTIFY_LAST
} jevent_t;

result_t os_notify(jevent_t event, void *param);


#endif

