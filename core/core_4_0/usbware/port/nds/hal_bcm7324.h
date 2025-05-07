/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _HAL_BCM7324_H_
#define _HAL_BCM7324_H_

#include "includes.h"
#include "hal.h"
#include "type.h"
#include "hditype.h"
#include "hdiusb.h"

#define BCM7324_IRQ_NUM_0                36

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

#endif /* _HAL_BCM7324_H_ */
