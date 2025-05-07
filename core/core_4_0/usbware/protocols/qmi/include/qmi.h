/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */

#ifndef _QMI_H_
#define _QMI_H_

#include "qmi_defs.h"
#include <uw_errno.h>
#include <uw_types.h>

typedef struct qmi_svc_version {
    uint16_t    major;
    uint16_t    minor;
    uint16_t    addendum_major;
    uint16_t    addendum_minor;
} qmi_svc_version_t;

typedef uint8_t ipv4_addr_t[4];

typedef struct qmi_channel_rate {
    uint32_t    curr_tx_rate;   /* Current Tx rate in bits per second */
    uint32_t    curr_rx_rate;   /* Current Rx rate in bits per second */
    uint32_t    max_tx_rate;    /* Max Tx rate in bits per second */
    uint32_t    max_rx_rate;    /* Max Rx rate in bits per second */
} qmi_channel_rate_t;

#define QMI_CONN_STATS_TX               (1 << 0)
#define QMI_CONN_STATS_RX               (1 << 1)
#define QMI_CONN_STATS_TX_ERR           (1 << 2)
#define QMI_CONN_STATS_RX_ERR           (1 << 3)
#define QMI_CONN_STATS_TX_OFL           (1 << 4)
#define QMI_CONN_STATS_RX_OFL           (1 << 5)
#define QMI_CONN_STATS_ALL              0x3f

typedef struct qmi_conn_stats {
    uint32_t    tx_ok_count;    /* Number of packets sent without error */
    uint32_t    rx_ok_count;    /* Number of packets received without error */
    uint32_t    tx_err_count;   /* Number of outgoing packets with framing error
                                 */
    uint32_t    rx_err_count;   /* Number of incoming packets with framing error
                                 */
    uint32_t    tx_ofl_count;   /* Number of packets dropped because Tx buffer
                                   overflowed */
    uint32_t    rx_ofl_count;   /* Number of packets dropped because Rx buffer
                                   overflowed */
} qmi_conn_stats_t;

typedef struct qmi_data_bearer_tech {
    uint8_t     current_nw;     /* Current network type of data bearer */
    uint32_t    rat_mask;       /* Radio access technology mask */
    uint32_t    so_mask;        /* Service option mask */
} qmi_data_bearer_tech_t;

typedef struct qmi_conn_status_ind {
    qmi_conn_status_t     conn_status;     /* One of the QMI_CONN_STATUS...
                                            * values */
    bool_t                reconfig_required;
    qmi_call_end_reason_t call_end_reason; /* May be set if status is set to
                                            * QMI_CONN_STATUS_DISCONNECTED */
} qmi_conn_status_ind_t;

#define QMI_CONN_TECH_PREF              (1 << 0)
#define QMI_CONN_PROFILE_INDEX          (1 << 1)
#define QMI_CONN_PRIMARY_DNS_PREF       (1 << 2)
#define QMI_CONN_SECONDARY_DNS_PREF     (1 << 3)
#define QMI_CONN_PRIMARY_NBNS_PREF      (1 << 4)
#define QMI_CONN_SECONDARY_NBNS_PREF    (1 << 5)
#define QMI_CONN_IP_ADDRESS_PREF        (1 << 6)
#define QMI_CONN_AUTHENTICATION_PREF    (1 << 7)
#define QMI_CONN_ALL                    0xff

#define QMI_MAX_STR_SIZE        256
#define QMI_MAX_PIN_SIZE        12
/* Max string size in USB_CONFIG structure */
#define GSM_CONFIG_STRING_MAXSIZE      (25)    /*!< including null-termination */

typedef struct {
    uint32_t            msec[2];
    bool_t              is_connected;
} qmi_call_duration_t;

typedef struct qmi_conn_param {
    uint8_t     tech_pref;
    uint8_t     profile_index;
    ipv4_addr_t primary_dns_pref;
    ipv4_addr_t secondary_dns_pref;
    ipv4_addr_t primary_nbns_pref;
    ipv4_addr_t secondary_nbns_pref;
    ipv4_addr_t ipv4_addr_pref;
    uint8_t     auth_pref;
} qmi_conn_param_t;

typedef struct {
    uint32_t            param_bm;
    qmi_conn_param_t    param;
    const uint8_t       apn_name[GSM_CONFIG_STRING_MAXSIZE];
    const uint8_t       username[GSM_CONFIG_STRING_MAXSIZE];
    const uint8_t       password[GSM_CONFIG_STRING_MAXSIZE];
    uint32_t            timeout;
} qmi_start_network_t;

typedef struct umts_qos {
    uint8_t     traffic_class;
    uint32_t    max_uplink_bitrate;
    uint32_t    max_downlink_bitrate;
    uint32_t    guaranteed_uplink_bitrate;
    uint32_t    guaranteed_downlink_bitrate;
    uint8_t     qos_delivery_order;
    uint32_t    max_sdu_size;
    uint8_t     sdu_error_ratio;
    uint8_t     residual_ber_ratio;
    uint8_t     delivery_erroneous_sdus;
    uint32_t    transfer_delay;         /* milliseconds */
    uint32_t    traffic_handling_priority;
} umts_qos_t;

typedef struct gprs_qos {
    uint32_t    precedence_class;
    uint32_t    delay_class;
    uint32_t    reliability_class;
    uint32_t    peak_throughput_class;
    uint32_t    mean_throughput_class;
} gprs_qos_t;

#define QMI_PROFILE_NAME                (1 << 0)
#define QMI_PROFILE_PDP_TYPE            (1 << 1)
#define QMI_PROFILE_APN_NAME            (1 << 2)
#define QMI_PROFILE_PRIMARY_DNS_PREF    (1 << 3)
#define QMI_PROFILE_SECONDARY_DNS_PREF  (1 << 4)
#define QMI_PROFILE_UMTS_QOS_REQ        (1 << 5)
#define QMI_PROFILE_UMTS_QOS_MIN        (1 << 6)
#define QMI_PROFILE_GPRS_QOS_REQ        (1 << 7)
#define QMI_PROFILE_GPRS_QOS_MIN        (1 << 8)
#define QMI_PROFILE_USERNAME            (1 << 9)
#define QMI_PROFILE_PASSWORD            (1 << 10)
#define QMI_PROFILE_AUTH_PREF           (1 << 11)
#define QMI_PROFILE_IPV4_ADDR_PREF      (1 << 12)
#define QMI_PROFILE_PCSCF_ADDR          (1 << 13)

typedef struct qmi_profile {
    uint8_t     profile_name[QMI_MAX_STR_SIZE];
    uint8_t     pdp_type;
    uint8_t     apn_name[QMI_MAX_STR_SIZE];
    ipv4_addr_t primary_dns_pref;
    ipv4_addr_t secondary_dns_pref;
    umts_qos_t  umts_qos_requested;
    umts_qos_t  umts_qos_minimum;
    gprs_qos_t  gprs_qos_requested;
    gprs_qos_t  gprs_qos_minimum;
    uint8_t     username[QMI_MAX_STR_SIZE];
    uint8_t     password[QMI_MAX_STR_SIZE];
    uint8_t     auth_pref;
    ipv4_addr_t ipv4_addr_pref;
    uint8_t     pcscf_addr_using_pco;
} qmi_profile_t;

#define QMI_PROFILE_TYPE_3GPP       0x00

typedef struct {
    uint8_t     profile_type;
    uint8_t     profile_index;
} qmi_profile_identifier_t;

typedef struct {
    qmi_profile_identifier_t    profile_id;
    uint8_t                     profile_name[QMI_MAX_STR_SIZE];
} qmi_profile_desc_t;

typedef struct {
    uint8_t             desc_n_actual;
    qmi_profile_desc_t  desc[1];
} qmi_profile_get_list_t;

typedef struct {
    qmi_profile_t       profile;
    uint16_t            profile_bm;
    uint8_t             profile_type;
    uint8_t             profile_index;
} qmi_profile_create_t;



#define QMI_RUNTIME_PROFILE_ID              (1 << 0)
#define QMI_RUNTIME_PROFILE_NAME            (1 << 1)
#define QMI_RUNTIME_PDP_TYPE                (1 << 2)
#define QMI_RUNTIME_APN_NAME                (1 << 3)
#define QMI_RUNTIME_DNS_ADDR                (1 << 4)
#define QMI_RUNTIME_GRANTED_QOS             (1 << 5)
#define QMI_RUNTIME_USERNAME                (1 << 6)
#define QMI_RUNTIME_AUTH_PROTOCOL           (1 << 7)
#define QMI_RUNTIME_IPV4_ADDR               (1 << 8)
#define QMI_RUNTIME_GATEWAY_INFO            (1 << 9)
#define QMI_RUNTIME_PCSCF_USING_PCO         (1 << 10)
#define QMI_RUNTIME_PCSCF_IPV4_ADDR_LIST    (1 << 11)
#define QMI_RUNTIME_PCSCF_DOMAIN_NAME_LIST  (1 << 12)
#define QMI_RUNTIME_ALL                     0x1fff

typedef struct {
    uint32_t    valid_bm;
    qmi_profile_identifier_t profile_id;
    uint8_t     profile_name[QMI_MAX_STR_SIZE];
    uint8_t     pdp_type;
    uint8_t     apn_name[QMI_MAX_STR_SIZE];
    ipv4_addr_t primary_dns_addr;
    ipv4_addr_t secondary_dns_addr;
    umts_qos_t  umts_qos_granted;
    gprs_qos_t  gprs_qos_granted;
    uint8_t     username[QMI_MAX_STR_SIZE];
    uint8_t     auth_protocol;
    ipv4_addr_t ipv4_addr;
    ipv4_addr_t ipv4_gateway_addr;
    ipv4_addr_t ipv4_subnet;
    uint8_t     pcscf_addr_using_pco;
#if 0 /* TODO: implement runtime arrays */
    uint32_t    num_pcscf_ipv4_addrs;
    uint8_t     *pcscf_ipv4_addr[4];
    uint32_t    num_pcscf_domain_names;
    uint8_t     *pcscf_domain_name[QMI_MAX_STR_SIZE];
#endif
} qmi_runtime_settings_t;

typedef struct {
    uint32_t    settings_bm;
    uint32_t    size_pcscf_ipv4_addrs;
    uint32_t    size_pcscf_domain_names;
} qmi_runtime_info_t;

typedef struct {
    uint8_t     esn[QMI_ESN_LEN];
    uint8_t     imei[QMI_IMEI_LEN];
    uint8_t     meid[QMI_MEID_LEN];
} qmi_device_serial_numbers_t;

typedef struct {
    /* pin[0] - PIN1 status, pin[1] - PIN2 status */
    struct {
        bool_t  is_set;         /* TRUE, if PIN status is present */
        uint8_t status;         /* One of the QMI_PIN_STATUS values */
        uint8_t verify_retries_left;
        uint8_t unblock_retries_left;
    } pin[2];
} qmi_pin_status_t;

typedef struct {
    uint8_t     pin_id; /* QMI_PIN1 or QMI_PIN2 */
    uint8_t     pin_str[QMI_MAX_PIN_SIZE];
} qmi_pin_info_t;

#define QMI_PIN_OP_ENABLE       1
#define QMI_PIN_OP_DISABLE      2
#define QMI_PIN_OP_VERIFY       3
#define QMI_PIN_OP_UNBLOCK      4
#define QMI_PIN_OP_CHANGE       5

#define QMI_PIN_RETRIES_UNKNOWN ((uint32_t)-1)

typedef struct {
    uint8_t             op;     /* One of the QMI_PIN_OP_... values */
    qmi_pin_info_t      pin;
    qmi_pin_info_t      pin_new; /* Relevant for UNBLOCK and CHANGE ops */

    /* On return, the retries_left values are set either
     * to QMI_PIN_RETRIES_UNKNOWN or to an actual value */
    uint32_t            verify_retries_left;
    uint32_t            unblock_retries_left;
} qmi_pin_op_t;

typedef struct {
    uint8_t     power_status;   /* QMI_POWER_ values */
    uint8_t     battery_lvl;    /* 0 - 100 */
} qmi_power_state_t;

#define QMI_NETWORK_DESC_LEN 21

typedef struct {
    uint16_t    mobile_country_code;    /* MCC, 0-999 */
    uint16_t    mobile_network_code;    /* MNC, 0-999 */
    uint8_t     network_desc[QMI_NETWORK_DESC_LEN]; /* NULL terminated string */
} qmi_mobile_network_t;

typedef struct {
    qmi_registration_state_t    registration_state;
    qmi_domain_attach_state_t   cs_attach_state; /* circuit switch */
    qmi_domain_attach_state_t   ps_attach_state; /* packet switch */
    qmi_network_type_t          registered_network; /* 3GPP, 3GPP2 */

    uint8_t                     radio_if_n;
    qmi_radio_if_t              radio_if[QMI_RADIO_IF_LAST];

    uint8_t                     data_caps_n;
    qmi_data_capability_t       data_caps[QMI_DATA_CAPABILITY_LAST];

    /* Roaming and Current PLMN are not set if the device is not registered */
    qmi_roaming_indicator_t     roaming; 
    qmi_mobile_network_t        current_plmn;
} qmi_serving_system_t;

typedef struct {
    int8_t              dbm; /* RSSI value, measured in dBm */
    qmi_radio_if_t      radio_if;
} qmi_rssi_report_t;

typedef struct {
    qmi_rssi_report_t   primary;

    uint8_t             additional_n;
    qmi_rssi_report_t   additional[QMI_RADIO_IF_LAST];
} qmi_rssi_t;

typedef struct {
    qmi_register_action_t       register_action;
    struct {
        uint16_t                mobile_country_code;
        uint16_t                mobile_network_code;
        qmi_radio_access_tech_t radio_access_tech;
    } manual_reg_info;
} qmi_network_register_t;

#define QMI_EV_CHANNEL_RATE     (1 << 0) /* Change of channel rate */
#define QMI_EV_STATS            (1 << 1) /* Rx/Tx statistics */
#define QMI_EV_BEARER_TECH      (1 << 2) /* Change of radio interface used for
                                          * the network interface, v1.4 */
#define QMI_EV_DORMANCY_STATUS  (1 << 3) /* Change of dormancy state of the
                                          * network interface */
#define QMI_EV_CONN_STATUS      (1 << 4) /* Change in the current data
                                          * connection status */
#define QMI_EV_SERVING_SYSTEM   (1 << 5) /* Change in the current serving system
                                          * registration state and/or technology
                                          */
#define QMI_EV_RSSI             (1 << 6) /* Change in RSSI */

#define QMI_EV_POWER_STATE      (1 << 7) /* Change in battery level */

#define QMI_EV_PIN_STATUS       (1 << 8) /* Change in PIN status */

#define QMI_EV_ALL              0x1ff

typedef struct qmi_event {
    uint32_t    type;           /* One of the QMI_EV_... values */

    union {
        /* QMI_EV_CHANNEL_RATE */
        qmi_channel_rate_t      rate;

        /* QMI_EV_STATS */
        qmi_conn_stats_t        stats;

        /* QMI_EV_BEARER_TECH */
        uint8_t                 bearer_10; /* only relevant for WDS < v1.4 */
        qmi_data_bearer_tech_t  bearer;

        /* QMI_EV_DORMANCY_STATUS */
        bool_t                  dormant;

        /* QMI_EV_CONN_STATUS */
        qmi_conn_status_ind_t   conn_status_ind;

        /* QMI_EV_SERVING_SYSTEM */
        qmi_serving_system_t    serving_system;

        /* QMI_EV_RSSI */
        qmi_rssi_report_t       rssi_report;

        /* QMI_EV_POWER_STATE */
        qmi_power_state_t       power_state;

        /* QMI_EV_PIN_STATUS */
        qmi_pin_status_t        pin_status;
    } u;
} qmi_event_t;

typedef void (*qmi_event_cb_t)(void *cb_priv, const qmi_event_t *event);

typedef struct {
    uint32_t            event_bm;

    uint8_t             stats_interval; /* seconds */
    uint8_t             stats_bm;

    uint8_t             rssi_thresholds_n; /* From 0 to 5 */
    int8_t              rssi_thresholds[QMI_RSSI_THRESHOLD_MAX]; /* dBm */

    uint8_t             battery_lvl_lower_limit;
    uint8_t             battery_lvl_upper_limit;
} qmi_set_event_params_t;

typedef struct {
    uint16_t             mobile_country_code;    /* MCC, 0-999 */
    uint16_t             mobile_network_code;    /* MNC, 0-999 */
    qmi_network_status_t network_status;
    uint8_t              network_desc[QMI_NETWORK_DESC_LEN]; /* NULL terminated
                                                                string */
} qmi_net_scan_info_t;

#endif /* _QMI_H_ */
