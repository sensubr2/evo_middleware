/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */

#ifndef _QMI_TRANSPORT_H_
#define _QMI_TRANSPORT_H_

#include "qmi.h"
#include <uw_types.h>

/* QMI send callback function definition */
typedef void (*qmi_send_cb_t)(void *arg);

/* QMI transport send functions definition */
typedef result_t (*qmi_transport_send_t)(void *tr_priv, mem_desc_h buffer,
    uint16_t length, qmi_send_cb_t cb, void *cb_priv);

/* QMI transport structure definition */
typedef struct {
    void                        *tr_priv;
    qmi_transport_send_t        send;
} qmi_transport_t;

/* QMI Link */
struct qmi_link;
typedef struct qmi_link qmi_link_t;

/* QMI message received API */
void qmi_link_msg_received(qmi_link_t *ql, uint32_t act_len, result_t status,
    void *rx_buf);

/* Init/uninit */
result_t qmi_init(void);
void qmi_uninit(void);

/* Enable a new link and attach it to all registered apps.
 * qmi_data_format takes one of the QMI_DATA_FORMAT_... values.
 */
result_t qmi_link_attach(qmi_transport_t *tr, struct qmi_link **ql);

result_t qmi_ctl_link_config(struct qmi_link *ql, bool_t qos,
    uint16_t qmi_data_format);

void qmi_ctl_link_unconfig(struct qmi_link *ql);

/* Disable a link and detach from all app's */
void qmi_link_detach(struct qmi_link *ql);

#endif

