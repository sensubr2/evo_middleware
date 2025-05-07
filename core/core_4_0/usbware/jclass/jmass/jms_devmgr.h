/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _JMS_DEVMGR_H_
#define _JMS_DEVMGR_H_

#define MAX_POSSIBLE_LUNS 9

#include "jms_scsi.h"

void device_lock(void *devmgr);
void device_unlock(void *devmgr);

result_t jms_init(void);
void jms_uninit(void);

result_t jms_devmgr_suspend_device(ms_device_t *device);
result_t jms_devmgr_resume_device(ms_device_t *device);
    
#endif

