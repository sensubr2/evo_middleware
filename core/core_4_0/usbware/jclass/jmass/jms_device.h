/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _JMS_DEVICE_H_
#define _JMS_DEVICE_H_

#include <jos.h>
#include "jms_scsi.h"
#include <uw_host_mass.h>

#define MEDIA_POLL_INTERVAL	2000 /* 2 seconds */

/* Create a new device (disk/cd/etc) and report to upper layer */
ms_device_t *device_init(void *transport, void *usbd_dev, uint8_t lun, 
    uint8_t subclass, void *devmgr);

/* Delete device, stop activity and report to upper layer */
void device_uninit(ms_device_t *device);

/* Device power management */
result_t device_suspend(ms_device_t *device);
result_t device_resume(ms_device_t *device);

/* Media polling management */
void device_start_polling(ms_device_t *device, bool_t immediately);
void device_stop_polling(ms_device_t *device);

/* List of supported device types */
result_t disk_attach(ms_device_t *device);
void disk_detach(ms_device_t *device);

/* Pointer to upper layer above mass storage */
extern uwh_mass_callbacks_t *upper_layer;

#endif

