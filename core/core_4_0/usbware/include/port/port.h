/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _PORT_H_
#define _PORT_H_

#include <config/config.h>
#include <uw_compiler.h>
#include <include/uw_controllers.h>
#include <include/os_common.h>

typedef void *os_bus_resource_h;
typedef void *os_bus_h;
typedef void *os_mutex_h;
typedef void *os_timer_h;
typedef void *os_msleep_h;

typedef void (*jthread_func)(void *);

#define ISR_DONT_CALL_SOFT_INTR 0
#define ISR_CALL_SOFT_INTR 1
#define ISR_NOT_RECOGNIZED -1

typedef int_t (*interrupt_handler)(void *);

typedef struct os_time {
    int32_t tv_sec;     /* seconds */
    int32_t tv_usec;    /* microseconds */
} os_time_t;

typedef enum {
    CONTROLLER_HOST,
    CONTROLLER_DEVICE,
    CONTROLLER_OTG
} controller_t;

#include "os/port_sync.h"
#include "os/port_mem.h"
#include "os/port_generic.h"
#include "os/port_bus.h"
#include "uw_args.h"

#ifdef CONFIG_BUS_PCI
# include <os_pci.h>
# include "os/port_pci.h"
#endif

#ifdef CONFIG_STATISTICS   
# include "os/port_statistics.h"
#endif

#if defined(CONFIG_TEST) && !defined(CONFIG_TEST_AUTORUN)
# include "os/port_test.h"
#endif

/* Usb stack API's to be used by the porting layer */

/* Initialize and load the stack */
result_t jstart_stack(uw_args_t *args);

/* Un-Initialize and un-load the stack */
void jstop_stack(void);

/* Register a controller with the host stack */
result_t add_generic_controller(os_bus_h bus, int_t id, void **handle);

/* Un-Register a controller */
result_t del_generic_controller(void *handle);

result_t generic_controller_suspend(void *handle);
result_t generic_controller_resume(void *handle);

#endif

