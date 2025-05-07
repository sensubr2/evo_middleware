/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _JOS_DRIVERS_H_
#define _JOS_DRIVERS_H_

#include <jos.h>
#include "jos_internal.h"

result_t jdrivers_init(void);
void jdrivers_uninit(void);

/* Drivers manipulation */
result_t jdriver_register(int_t type, driver_methods_t *methods,
    char *name, int_t id, uint32_t size);

result_t jdriver_attach(int_t type, jdevice_t device, int_t id, void *arg);
void jdriver_detach(jdevice_t device);

#endif

