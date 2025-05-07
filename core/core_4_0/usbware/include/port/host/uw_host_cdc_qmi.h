/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */

/* CDC QMI Class Driver API */

#ifndef _UW_HOST_CDC_QMI_H_
#define _UW_HOST_CDC_QMI_H_

#include "uw_host_cdc.h"
#include <protocols/qmi/include/qmi_transport.h>

typedef result_t (*uwh_qmi_get_link_t)(uwh_cdc_dev_h dev_ctx,
    qmi_link_t **ql);

typedef struct {
    /* Common power management operations */
    uwh_cdc_enable_t                    enable;
    uwh_cdc_disable_t                   disable;
    uwh_cdc_resume_t                    resume;
    uwh_cdc_suspend_t                   suspend;

    /* Common data transfer operations */
    uwh_cdc_write_t                     write;
    uwh_cdc_write_t                     write_safe;
    uwh_cdc_read_t                      read;
    uwh_cdc_read_t                      read_safe;

    /* CDC QMI accessor */
    uwh_qmi_get_link_t                  get_link;

} uwh_qmi_ops_t;

typedef result_t (*uwh_qmi_attach_cb_t)(uwh_cdc_dev_h dev_ctx,
    uwh_qmi_ops_t *ops, uwh_cdc_app_h *app_ctx);

typedef void (*uwh_qmi_detach_cb_t)(uwh_cdc_app_h app_ctx);

/* QMI Application Callbacks Structure - supplied at registration */
typedef struct {
    uwh_qmi_attach_cb_t                          attach;
    uwh_qmi_detach_cb_t                          detach;
} uwh_qmi_app_callbacks_t;

/* Application Registration Functions */
result_t uwh_qmi_register(uwh_qmi_app_callbacks_t *qmi_cb);
result_t uwh_qmi_unregister(void);

#endif

