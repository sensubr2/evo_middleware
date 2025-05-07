/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */

#ifndef _QMI_KERNEL_API_H_
#define _QMI_KERNEL_API_H_

#include "qmi.h"
#include <jos.h>

typedef struct qmi_la   *qmi_la_h;
struct qmi_link;

#ifdef __cplusplus
extern "C" {
#endif

/* Open control points for QMI services */
result_t qmik_link_open(struct qmi_link *ql, struct qmi_la **qla_p,
    qmi_event_cb_t event_cb, void *cb_priv);

/* Release control points */
void qmik_link_close(qmi_la_h qla);

/* Abort pending QMI requests */
void qmik_link_abort(qmi_la_h qla);

/* Start QMI event, optionally set a callback */
result_t qmik_set_events(qmi_la_h qla, qmi_set_event_params_t *event_params);

/* Get the array of service versions of the physical link */
void qmik_get_version_info(qmi_la_h qla, qmi_svc_version_t *ver);

/*
 * Wireless Data Service
 */
result_t qmik_start_network(qmi_la_h qla, qmi_start_network_t *s,
    qmi_call_end_reason_t *call_end_reason, qmi_error_t *qmi_error);

result_t qmik_stop_network(qmi_la_h qla, qmi_error_t *qmi_error);

result_t qmik_get_conn_status(qmi_la_h qla, qmi_conn_status_t *conn_status,
    qmi_error_t *qmi_error);

result_t qmik_get_conn_rate(qmi_la_h qla, qmi_channel_rate_t *rate,
    qmi_error_t *qmi_error);

result_t qmik_get_conn_stats(qmi_la_h qla, qmi_conn_stats_t *stats,
    uint8_t stats_bm, qmi_error_t *qmi_error);

result_t qmik_go_dormant(qmi_la_h qla, qmi_error_t *qmi_error);

result_t qmik_profile_create(qmi_la_h qla, qmi_profile_create_t *s,
    qmi_profile_identifier_t *profile_id);

result_t qmik_profile_modify(qmi_la_h qla, qmi_profile_create_t *s);

result_t qmik_profile_delete(qmi_la_h qla,
    qmi_profile_identifier_t *profile_id);

result_t qmik_profile_get_list(qmi_la_h qla, qmi_profile_desc_t desc[],
    uint8_t desc_n, uint8_t *desc_n_actual);

result_t qmik_profile_get(qmi_la_h qla, qmi_profile_t *profile,
    qmi_profile_identifier_t *profile_id);

result_t qmik_profile_get_default(qmi_la_h qla,
    qmi_profile_t *def_profile, uint8_t profile_type);

result_t qmik_get_runtime_settings(qmi_la_h qla,
    qmi_runtime_settings_t *settings, uint32_t settings_bm);

result_t qmik_get_call_duration(qmi_la_h qla, qmi_call_duration_t *s);

result_t qmik_get_conn_data_bearer(qmi_la_h qla,
    qmi_data_bearer_tech_t *bearer);

#ifdef CONFIG_QMI_DMS
/*
 * Device Management Service
 */
result_t qmik_get_device_mfr(qmi_la_h qla, uint8_t *buf,
    uint16_t length, uint16_t *actual_length, qmi_error_t *qmi_error);

result_t qmik_get_device_model_id(qmi_la_h qla, uint8_t *buf,
    uint16_t length, uint16_t *actual_length, qmi_error_t *qmi_error);

result_t qmik_get_device_rev_id(qmi_la_h qla, uint8_t *buf,
    uint16_t length, uint16_t *actual_length, qmi_error_t *qmi_error);

result_t qmik_get_msisdn(qmi_la_h qla, uint8_t *buf,
    uint16_t length, uint16_t *actual_length, qmi_error_t *qmi_error);

result_t qmik_get_device_hardware_rev(qmi_la_h qla, uint8_t *buf,
    uint16_t length, uint16_t *actual_length, qmi_error_t *qmi_error);

result_t qmik_get_device_serial_numbers(qmi_la_h qla,
    qmi_device_serial_numbers_t *sn, qmi_error_t *qmi_error);

result_t qmik_uim_get_pin_status(qmi_la_h qla, qmi_pin_status_t *pin_status,
    qmi_error_t *qmi_error);

result_t qmik_uim_pin_operation(qmi_la_h qla, qmi_pin_op_t *pin_op,
    qmi_error_t *qmi_error);

result_t qmik_get_operating_mode(qmi_la_h qla, qmi_operating_mode_t *mode,
    qmi_error_t *qmi_error);

result_t qmik_set_operating_mode(qmi_la_h qla, qmi_operating_mode_t mode,
    qmi_error_t *qmi_error);
#endif

#ifdef CONFIG_QMI_NAS
/*
 * Network Access Service
 */
result_t qmik_network_scan_abort(qmi_la_h qla, qmi_error_t *qmi_error);

result_t qmik_get_home_network(qmi_la_h qla,
    qmi_mobile_network_t *home_network, qmi_error_t *qmi_error);

result_t qmik_get_serving_system(qmi_la_h qla,
    qmi_serving_system_t *serving_system, qmi_error_t *qmi_error);

result_t qmik_get_rssi(qmi_la_h qla, qmi_rssi_t *rssi,
    qmi_error_t *qmi_error);

result_t qmik_initiate_network_register(qmi_la_h qla,
    qmi_network_register_t *net_reg, qmi_error_t *qmi_error);

result_t qmik_initiate_attach(qmi_la_h qla,
    qmi_ps_attach_action_t attach, qmi_error_t *qmi_error);

result_t qmik_perform_network_scan(qmi_la_h qla,
    qmi_net_scan_info_t *net_info, uint32_t net_info_n,
    uint32_t *actual_net_info_n, qmi_error_t *qmi_error);
#endif

#ifdef __cplusplus
}
#endif

#endif
