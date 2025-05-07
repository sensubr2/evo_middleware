/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _HAL_H_
#define _HAL_H_

/* HAL APIs */

typedef void *hal_bus_resource_h;
typedef void *hal_bus_h;
typedef void *hal_dma_channel_h;

typedef enum {
    HAL_ISR_HANDLED,
    HAL_ISR_UNKNOWN
} isr_result_t;

typedef isr_result_t (*isr_callback_t)(void *arg);

typedef enum {
    HAL_RES_IRQ = 1,    /* Interrupt lines */
    HAL_RES_REG,        /* Controller registers */
    HAL_RES_PCI,        /* PCI registers */
    HAL_RES_DMA         /* DMA Controller */
} hal_resource_type_t;

typedef enum {
    HAL_CONTROLLER_DEVICE,
    HAL_CONTROLLER_HOST,
    HAL_CONTROLLER_TRANSCEIVER
} hal_child_type_t;

/* Resource management */

hal_bus_resource_h hal_alloc_resource(hal_bus_h bus_h, 
    hal_resource_type_t type, int_t id);

void hal_release_resource(hal_bus_h bus_h, hal_bus_resource_h res_h);

/* Interrupt management */

result_t hal_interrupt_setup(hal_bus_resource_h res_h, 
    isr_callback_t isr_func, void *isr_arg);

result_t hal_interrupt_teardown(hal_bus_resource_h res_h);

/* Register space access */

uint8_t  hal_reg_read_1(hal_bus_resource_h res_h, uint32_t offset);
uint16_t hal_reg_read_2(hal_bus_resource_h res_h, uint32_t offset);
uint32_t hal_reg_read_4(hal_bus_resource_h res_h, uint32_t offset);

void hal_reg_write_1(hal_bus_resource_h res_h, uint32_t offset, uint8_t value);
void hal_reg_write_2(hal_bus_resource_h res_h, uint32_t offset, uint16_t value);
void hal_reg_write_4(hal_bus_resource_h res_h, uint32_t offset, uint32_t value);

/* DMA Channels, memory */

result_t hal_dma_alloc_channel(hal_bus_resource_h res_h, uint8_t is_rx, 
    hal_dma_channel_h *dma_channel_h);

void hal_dma_free_channel(hal_bus_resource_h res_h, 
    hal_dma_channel_h dma_channel_h);

result_t hal_dma_start_transfer(hal_bus_resource_h res_h, 
    hal_dma_channel_h dma_channel_h,
    phys_addr cpu_addr, phys_addr usb_addr, uint32_t size,
    void (*callback)(void *), void *arg);

uint32_t hal_dma_stop_transfer(hal_bus_resource_h res_h, 
    hal_dma_channel_h dma_channel_h);

result_t hal_dma_alloc_memory(uint32_t size,
	void **vaddr, void **paddr, uint16_t flags, void **cookie);

void hal_dma_free_memory(void *cookie);

/* Connection tree management */

hal_bus_h hal_get_child(hal_bus_h bus_h, hal_child_type_t type, uint8_t port);

int_t hal_get_controller_id(hal_bus_h bus_h);

/* HW initialization */

result_t hal_init(void);
void hal_uninit(void);

/* Porting layer APIs */

typedef void *os_controller_h;

result_t os_controller_add(hal_bus_h bus, int_t id, os_controller_h *handle);
result_t os_controller_remove(os_controller_h handle);

#endif

