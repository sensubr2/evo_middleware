/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _JMS_TRANSPORT_H_
#define _JMS_TRANSPORT_H_

/* Functions for use by upper layer */
result_t jms_transfer(void *dev_h, uint8_t lun, 
    uint8_t *cmd, int_t cmdlen, int_t is_read, uint32_t timeout, 
    mem_desc_h data, uint32_t data_len, uint8_t flags, 
    uint32_t *actual_data_len);

/* Transport calls these functions on device attach/detach */
result_t jms_devmgr_attach(void *transport, void *usbd_dev, uint8_t maxlun, 
    uint8_t subclass, void **context);

void jms_devmgr_detach(void *context);

/* Device power management */
result_t jms_devmgr_suspend(void *context);
void jms_devmgr_resume(void *context);

result_t jms_transport_suspend_self(void *dev_h);
result_t jms_transport_resume_self(void *dev_h);

#endif

