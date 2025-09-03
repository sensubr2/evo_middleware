/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _HAL_BCM7454_H_
#define _HAL_BCM7454_H_

#include "includes.h"
#include "hal.h"
#include "type.h"
#include "hditype.h"
#include "hdiusb.h"
//#include <interrup.h>
//#include <test/driver/HDI_test.h>

#define BCM7454_INTERRUPT_LEVEL          2
#define BCM7454_IRQ_NUM_0                36
#define BCM7454_IRQ_NUM_1                37

#define HAL_TICKS_PER_SECOND            100

#define NOT_IMPLEMENTED(func) os_printf("%s: Not implemented yet\n", func);

typedef struct hal_bus hal_bus_t;

/* Generic resource on the bus */
typedef struct hal_bus_resource {
    hal_resource_type_t         type;
    int                         id;
    union {
	uint32_t                mem_addr;
	uint32_t                irq_num;
    } rsrc;
    void                        *data;
    struct hal_bus_resource     *next;
    hal_bus_t                   *bus;
    isr_callback_t              isr_func;
    void                        *isr_arg;
} hal_bus_resource_t;

/* Bus structure (one per controller) */
struct hal_bus {
    uint32_t                    type;
    hal_bus_resource_t          *resources;
    os_controller_h             controller_h;
    struct hal_bus              *next;
    uint8_t                     device_no;
};

result_t hal_add_new_controller(uint8_t device_no, uint16_t type, 
    uint32_t base_address);

#endif /* _HAL_BCM7454_H_ */
