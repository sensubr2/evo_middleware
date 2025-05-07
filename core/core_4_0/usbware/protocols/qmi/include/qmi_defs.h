/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */

#ifndef _QMI_DEFS_H_
#define _QMI_DEFS_H_

#include <uw_types.h>

enum qmi_result {
    QMI_RESULT_SUCCESS = 0x0000,
    QMI_RESULT_FAILURE = 0x0001
};

typedef uint16_t qmi_result_t;

enum qmi_error {
    QMI_ERR_NONE                        = 0x0000,
    QMI_ERR_MALFORMED_MSG               = 0x0001,
    QMI_ERR_NO_MEMORY                   = 0x0002,
    QMI_ERR_INTERNAL                    = 0x0003,
    QMI_ERR_ABORTED                     = 0x0004,
    QMI_ERR_CLIENT_IDS_EXHAUSTED        = 0x0005,
    QMI_ERR_UNABORTABLE_TRANSACTION     = 0x0006,
    QMI_ERR_INVALID_CLIENT_ID           = 0x0007,
    QMI_ERR_INVALID_HANDLE              = 0x0009,
    QMI_ERR_INVALID_PROFILE             = 0x000A,
    QMI_ERR_INVALID_PINID               = 0x000B,
    QMI_ERR_INCORRECT_PIN               = 0x000C,
    QMI_ERR_NO_NETWORK_FOUND            = 0x000D,
    QMI_ERR_CALL_FAILED                 = 0x000E,
    QMI_ERR_OUT_OF_CALL                 = 0x000F,
    QMI_ERR_NOT_PROVISIONED             = 0x0010,
    QMI_ERR_MISSING_ARG                 = 0x0011,
    QMI_ERR_ARG_TOO_LONG                = 0x0013,
    QMI_ERR_INVALID_TX_ID               = 0x0016,
    QMI_ERR_DEVICE_IN_USE               = 0x0017,
    QMI_ERR_OP_NETWORK_UNSUPPORTED      = 0x0018,
    QMI_ERR_OP_DEVICE_UNSUPPORTED       = 0x0019,
    QMI_ERR_NO_EFFECT                   = 0x001A,
    QMI_ERR_NO_FREE_PROFILE             = 0x001B,
    QMI_ERR_INVALID_PDP_TYPE            = 0x001C,
    QMI_ERR_INVALID_TECH_PREF           = 0x001D,
    QMI_ERR_INVALID_PROFILE_TYPE        = 0x001E,
    QMI_ERR_INVALID_SERVICE_TYPE        = 0x001F,
    QMI_ERR_INVALID_REGISTER_ACTION     = 0x0020,
    QMI_ERR_INVALID_PS_ATTACH_ACTION    = 0x0021,
    QMI_ERR_AUTHENTICATION_FAILED       = 0x0022,
    QMI_ERR_PIN_BLOCKED                 = 0x0023,
    QMI_ERR_PIN_PERM_BLOCKED            = 0x0024,
    QMI_ERR_UIM_NOT_INITIALIZED         = 0x0025,
    QMI_ERR_MAX_QOS_REQUESTS_IN_USE     = 0x0026,
    QMI_ERR_INCORRECT_FLOW_FILTER       = 0x0027,
    QMI_ERR_NETWORK_QOS_UNAWARE         = 0x0028,
    QMI_ERR_INVALID_QOS_ID              = 0x0029,
    QMI_ERR_NUM_QOS_IDS                 = 0x002A,
    QMI_ERR_FLOW_SUSPENDED              = 0x002C,
    QMI_ERR_INVALID_DATA_FORMAT         = 0x002D,
    QMI_ERR_INVALID_ARG                 = 0x0030,
    QMI_ERR_INVALID_TRANSITION          = 0x003C,
    QMI_ERR_INVALID_QMI_CMD             = 0x0047,
    QMI_ERR_INFO_UNAVAILABLE            = 0x004A,
    QMI_ERR_BUNDLING_NOT_SUPPORTED      = 0x004D
};

typedef uint16_t qmi_error_t;

/* Service type */
enum qmi_svc_type {
    QMI_CTL             = 0x00,
    QMI_WDS             = 0x01,
    QMI_DMS             = 0x02,
    QMI_NAS             = 0x03,
    QMI_QOS             = 0x04,
    QMI_SERVICE_LAST
};

typedef uint8_t qmi_svc_type_t;

typedef uint8_t qmi_client_id_t;

/* QMI PDU header, 80-VB816-1, Figure 4-1 */
typedef struct {
    uw_u8_t       ctl_flags;      /* QMI_PDU_... */
    uw_u16_t      transaction_id;
} qmi_pdu_hdr_t;
#define QMI_PDU_REQUEST         0
#define QMI_PDU_RESPONSE        (1 << 1)
#define QMI_PDU_INDICATION      (1 << 2)

#define QMI_PDU_TYPE            \
    (QMI_PDU_REQUEST | QMI_PDU_RESPONSE | QMI_PDU_INDICATION)

/* QMI service message header, 80-VB816-1, Figure 4-1 */
typedef struct {
    uw_u16_t      msg_id;
    uw_u16_t      length;
} qmi_msg_hdr_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
} tlv_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       val;
} tlv_u8_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u16_t      val;
} tlv_u16_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u32_t      val;
} tlv_u32_t;

#define TLV_RESPONSE_RESULT 0x02
typedef struct {
    uw_u8_t       type;           /* must be TLV_RESPONSE_RESULT */
    uw_u16_t      length;         /* must be 4 */
    uw_u16_t      qmi_result;
    uw_u16_t      qmi_error;
} tlv_response_result_t;

/*
 * QMUX definitions
 */

/* Interface type */
#define IF_QMUX                 0x01

#define QMUX_MESSAGE_MAX        0x4000 /* Linux limit on EHCI control request */
                                       /* data size  */

/* QMUX PDU header, 80-VB816-1, Table 3-2 */
typedef struct {
    uw_u8_t               type;
    uw_u16_t              length;         /* Length of QMUX message,
                                           excluding the "type" byte */
    uw_u8_t               ctl_flags;      /* QMUX_PDU_... */
    uw_u8_t               svc_type;
    uw_u8_t               client_id;
} qmux_pdu_hdr_t;

#define QMUX_PDU_CONTROL_POINT  0
#define QMUX_PDU_SERVICE        (1 << 7)

/*
 * QMI_CTL definitions
 */

#define QMI_CTL_SET_INSTANCE_ID                 0x0020
#define TLV_CTL_SET_INSTANCE_ID_HOST            0x01
#define TLV_CTL_SET_INSTANCE_ID_QMI_LINK        0x01

#define QMI_CTL_GET_VERSION_INFO                0x0021
#define TLV_CTL_GET_VERSION_INFO_LIST           0x01
#define TLV_CTL_GET_VERSION_INFO_ADDENDUM_LIST  0x10

#define QMI_CTL_GET_CLIENT_ID                   0x0022
#define TLV_CTL_GET_CLIENT_ID                   0x01

#define QMI_CTL_RELEASE_CLIENT_ID               0x0023
#define QMI_CTL_REVOKE_CLIENT_ID_IND            0x0024
#define QMI_CTL_INVALID_CLIENT_ID_IND           0X0025
#define TLV_CTL_CLIENT_ID_INFO                  0x01

#define QMI_CTL_SET_DATA_FORMAT                 0x0026
#define TLV_CTL_SET_DATA_FORMAT_QOS             0x01
#define TLV_CTL_SET_DATA_FORMAT_PROTOCOL        0x10

#define QMI_CTL_CLIENT_ID               0       /* QMI_CTL control point has
                                                   a fixed client ID */

#define QMI_BROADCAST_CLIENT_ID         0xff    /* A broadcast message that
                                                   pertains to all control
                                                   points */

/* QMI_CTL PDU header, 80-VB816-3, Table 2-1 */
typedef struct {
    uw_u8_t       ctl_flags;
    uw_u8_t       transaction_id;
} qmi_ctl_pdu_hdr_t;
#define QMI_CTL_PDU_REQUEST     0
#define QMI_CTL_PDU_RESPONSE    (1 << 0)
#define QMI_CTL_PDU_INDICATION  (1 << 1)

#define QMI_CTL_PDU_TYPE        \
    (QMI_CTL_PDU_REQUEST | QMI_CTL_PDU_RESPONSE | QMI_CTL_PDU_INDICATION)

/* QMI_CTL_SET_INSTANCE_ID, 80-VB816-3, 3.1 */
typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       host_link_id;
} tlv_host_driver_instance_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       host_link_id;
    uw_u8_t       device_link_id;
} tlv_qmi_link_id_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       num_instances;
} tlv_qmi_svc_ver_list_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       addendum_label_length;
} tlv_addendum_ver_list_t;

/* An element of an array that follows tlv_qmi_svc_ver_list_t or
 * tlv_addendum_ver_list_t */
typedef struct {
    uw_u8_t       svc_type;
    uw_u16_t      major;
    uw_u16_t      minor;
} qmi_ver_list_elem_t;

/* QMI_CTL_GET_CLIENT_ID, 80-VB816-3, 3.3 */
typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       svc_type;
} tlv_qmi_service_type_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       svc_type;
    uw_u8_t       client_id;
} tlv_assigned_client_id_t;

typedef tlv_assigned_client_id_t        tlv_released_client_id_t;

/* QMI_CTL_SET_DATA_FORMAT, 80-VB816-3, 3.7 */

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       qos;
} tlv_data_format_qos_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u16_t      prot;
} tlv_data_format_prot_t;
#define QMI_DATA_FORMAT_DEFAULT         0x00
#define QMI_DATA_FORMAT_ETHERNET        0x01
#define QMI_DATA_FORMAT_IP              0x02

/*
 * Wireless Data Service
 */

/* Reset WDS service-state variables of the requesting control point */
#define QMI_WDS_RESET                                   0x0000 

#define QMI_WDS_SET_EVENT_REPORT                        0x0001
#define TLV_WDS_SET_EVENT_REPORT_CURRENT_CHANNEL_RATE   0x10
#define TLV_WDS_SET_EVENT_REPORT_TRANSFER_STATISTICS    0x11
#define TLV_WDS_SET_EVENT_REPORT_CURRENT_DATA_BEARER_V10 0x12 /* deprecated */
#define TLV_WDS_SET_EVENT_REPORT_DORMANCY_STATUS        0x13
#define TLV_WDS_SET_EVENT_REPORT_CURRENT_DATA_BEARER    0x14

#define QMI_WDS_EVENT_REPORT_IND                        0x0001
#define TLV_WDS_EVENT_REPORT_TX_PACKETS_OK              0x10
#define TLV_WDS_EVENT_REPORT_RX_PACKETS_OK              0x11
#define TLV_WDS_EVENT_REPORT_TX_PACKET_ERRORS           0x12
#define TLV_WDS_EVENT_REPORT_RX_PACKET_ERRORS           0x13
#define TLV_WDS_EVENT_REPORT_TX_OVERFLOWS               0x14
#define TLV_WDS_EVENT_REPORT_RX_OVERFLOWS               0x15
#define TLV_WDS_EVENT_REPORT_CHANNEL_RATE               0x16
#define TLV_WDS_EVENT_REPORT_DATA_BEARER                0x17
#define TLV_WDS_EVENT_REPORT_DORMANCY_STATUS            0x18
#define TLV_WDS_EVENT_REPORT_CURRENT_DATA_BEARER        0x1d

#define QMI_WDS_ABORT                                   0x0002 
#define TLV_WDS_ABORT_TX_ID                             0x01

#define QMI_WDS_START_NETWORK_INTERFACE                 0x0020
#define TLV_WDS_START_NETWORK_TECHNOLOGY                0x30
#define TLV_WDS_START_NETWORK_PROFILE_IDENTIFIER        0x31
#define TLV_WDS_START_NETWORK_PRIMARY_DNS_ADDRESS       0x10
#define TLV_WDS_START_NETWORK_SECONDARY_DNS_ADDRESS     0x11
#define TLV_WDS_START_NETWORK_PRIMARY_NBNS_ADDRESS      0x12
#define TLV_WDS_START_NETWORK_SECONDARY_NBNS_ADDRESS    0x13
#define TLV_WDS_START_NETWORK_APN                       0x14
#define TLV_WDS_START_NETWORK_IP_ADDRESS                0x15
#define TLV_WDS_START_NETWORK_AUTHENTICATION            0x16
#define TLV_WDS_START_NETWORK_USERNAME                  0x17
#define TLV_WDS_START_NETWORK_PASSWORD                  0x18
#define TLV_WDS_START_NETWORK_PACKET_DATA_HANDLE        0x01
#define TLV_WDS_START_NETWORK_CALL_END_REASON           0x10

#define QMI_WDS_STOP_NETWORK_INTERFACE                  0x0021
#define TLV_WDS_STOP_NETWORK_PACKET_DATA_HANDLE         0x01

#define QMI_WDS_GET_PKT_SRVC_STATUS                     0x0022
#define TLV_WDS_GET_PKT_SRVC_STATUS                     0x01

#define QMI_WDS_PKT_SRVC_STATUS_IND                     0x0022
#define TLV_WDS_PKT_SRVC_STATUS_IND                     0x01
#define TLV_WDS_GET_PKT_SRVC_STATUS_CALL_END_REASON     0x10

#define QMI_WDS_GET_CURRENT_CHANNEL_RATE                0x0023
#define TLV_WDS_GET_CURRENT_CHANNEL_RATE                0x01

#define QMI_WDS_GET_PKT_STATISTICS                      0x0024
#define TLV_WDS_GET_PKT_STATISTICS                      0x01
#define TLV_WDS_GET_PKT_STATISTICS_TX_PACKETS_OK        0x10
#define TLV_WDS_GET_PKT_STATISTICS_RX_PACKETS_OK        0x11
#define TLV_WDS_GET_PKT_STATISTICS_TX_PACKET_ERRORS     0x12
#define TLV_WDS_GET_PKT_STATISTICS_RX_PACKET_ERRORS     0x13
#define TLV_WDS_GET_PKT_STATISTICS_TX_OVERFLOWS         0x14
#define TLV_WDS_GET_PKT_STATISTICS_RX_OVERFLOWS         0x15

/* Drop the traffic channel immediately. The traffic may be resumed as soon
 * as data is next sent over the network interface. */
#define QMI_WDS_GO_DORMANT                              0x0025

/* Profile create/modify/delete/get list/get by index/get default/get current */
#define QMI_WDS_CREATE_PROFILE                          0x0027
#define TLV_WDS_CREATE_PROFILE_TYPE                     0x01
#define TLV_WDS_CREATE_PROFILE_NAME                     0x10
#define TLV_WDS_CREATE_PROFILE_PDP_TYPE                 0x11
#define TLV_WDS_CREATE_PROFILE_APN                      0x14
#define TLV_WDS_CREATE_PROFILE_PRIMARY_DNS_IPV4_ADDR    0x15
#define TLV_WDS_CREATE_PROFILE_SECONDARY_DNS_IPV4_ADDR  0x16
#define TLV_WDS_CREATE_PROFILE_UMTS_REQUESTED_QOS       0x17
#define TLV_WDS_CREATE_PROFILE_UMTS_MINIMUM_QOS         0x18
#define TLV_WDS_CREATE_PROFILE_GPRS_REQUESTED_QOS       0x19
#define TLV_WDS_CREATE_PROFILE_GPRS_MINIMUM_QOS         0x1a
#define TLV_WDS_CREATE_PROFILE_USERNAME                 0x1b
#define TLV_WDS_CREATE_PROFILE_PASSWORD                 0x1c
#define TLV_WDS_CREATE_PROFILE_AUTHENTICATION           0x1d
#define TLV_WDS_CREATE_PROFILE_IPV4_ADDRESS             0x1e
#define TLV_WDS_CREATE_PROFILE_PCSCF_USING_PCO          0x1f
#define TLV_WDS_CREATE_PROFILE_IDENTIFIER               0x01

#define QMI_WDS_MODIFY_PROFILE_SETTINGS                 0x0028
#define TLV_WDS_MODIFY_PROFILE_IDENTIFIER               0x01

#define QMI_WDS_DELETE_PROFILE                          0x0029
#define TLV_WDS_DELETE_PROFILE_IDENTIFIER               0x01

#define QMI_WDS_GET_PROFILE_LIST                        0x002A
#define TLV_WDS_GET_PROFILE_LIST                        0x01

#define QMI_WDS_GET_PROFILE_SETTINGS                    0x002B
#define TLV_WDS_GET_PROFILE_IDENTIFIER                  0x01

#define QMI_WDS_GET_DEFAULT_SETTINGS                    0x002C
#define TLV_WDS_GET_PROFILE_TYPE                        0x01

#define QMI_WDS_GET_RUNTIME_SETTINGS                    0x002D
#define TLV_WDS_GET_RUNTIME_SETTINGS_REQUESTED          0x10
#define TLV_WDS_GET_RUNTIME_PROFILE_IDENTIFIER          0x1f
#define TLV_WDS_GET_RUNTIME_IPV4_GATEWAY                0x20
#define TLV_WDS_GET_RUNTIME_IPV4_SUBNET                 0x21
#define TLV_WDS_GET_RUNTIME_PCSCF_USING_PCO             0x22
#define TLV_WDS_GET_RUNTIME_PCSCF_IPV4_ADDR             0x23
#define TLV_WDS_GET_RUNTIME_PCSCF_FQDN_LIST             0x24

/* Mobile IP settings, only apply to some devices on CDMA networks */
#define QMI_WDS_SET_MIP_MODE                            0x002E
#define TLV_WDS_SET_MIP_MODE                            0x01

#define QMI_WDS_GET_MIP_MODE                            0x002F
#define TLV_WDS_GET_MIP_MODE                            0x01

/* Query the current traffic channel status */
#define QMI_WDS_GET_DORMANCY_STATUS                     0x0030
#define TLV_WDS_GET_DORMANCY_STATUS                     0x01

/* Query the duration of current call, in milliseconds */
#define QMI_WDS_GET_CALL_DURATION                       0x0035
#define TLV_WDS_GET_CALL_DURATION_CURRENT               0x01
#define TLV_WDS_GET_CALL_DURATION_LAST                  0x10

/* Query the current network type and radio access technology */
#define QMI_WDS_GET_CURRENT_DATA_BEARER_TECHNOLOGY      0x0044
#define TLV_WDS_GET_CURRENT_DATA_BEARER_TECHNOLOGY      0x01

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       tech_pref;
} tlv_tech_pref_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       profile_id;
} tlv_profile_id_t;

/* DNS, NBNS, IP */
typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u32_t      address;
} tlv_net_address_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u32_t      pkt_data_handle;
} tlv_packet_data_handle_t;

#define QMI_CONN_STATUS_DISCONNECTED    1
#define QMI_CONN_STATUS_CONNECTED       2
#define QMI_CONN_STATUS_SUSPENDED       3
#define QMI_CONN_STATUS_AUTHENTICATING  4

typedef uint8_t qmi_conn_status_t;

typedef tlv_u8_t tlv_conn_status_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u16_t      call_end_reason;
} tlv_call_end_reason_t;

enum qmi_call_end_reason {
    /* Technology agnostic call end reasons */
    QMI_WDS_CALL_END_REASON_UNSPECIFIED                         = 1,
    QMI_WDS_CALL_END_REASON_CLIENT_END                          = 2,
    QMI_WDS_CALL_END_REASON_NO_SRV                              = 3,
    QMI_WDS_CALL_END_REASON_FADE                                = 4,
    QMI_WDS_CALL_END_REASON_REL_NORMAL                          = 5,
    QMI_WDS_CALL_END_REASON_ACC_IN_PROG                         = 6,
    QMI_WDS_CALL_END_REASON_ACC_FAIL                            = 7,
    QMI_WDS_CALL_END_REASON_REDIR_OR_HANDOFF                    = 8,
    QMI_WDS_CALL_END_REASON_CLOSE_IN_PROGRESS                   = 9,
    QMI_WDS_CALL_END_REASON_AUTH_FAILED                         = 10,

    /* CDMA call end reasons */
    QMI_WDS_CALL_END_REASON_CDMA_LOCK                           = 500,
    QMI_WDS_CALL_END_REASON_INTERCEPT                           = 501,
    QMI_WDS_CALL_END_REASON_REORDER                             = 502,
    QMI_WDS_CALL_END_REASON_REL_SO_REJ                          = 503,
    QMI_WDS_CALL_END_REASON_INCOM_CALL                          = 504,
    QMI_WDS_CALL_END_REASON_ALERT_STOP                          = 505,
    QMI_WDS_CALL_END_REASON_ACTIVATION                          = 506,
    QMI_WDS_CALL_END_REASON_MAX_ACCESS_PROBE                    = 507,
    QMI_WDS_CALL_END_REASON_CCS_NOT_SUPPORTED_BY_BS             = 508,
    QMI_WDS_CALL_END_REASON_NO_RESPONSE_FROM_BS                 = 509,
    QMI_WDS_CALL_END_REASON_REJECTED_BY_BS                      = 510,
    QMI_WDS_CALL_END_REASON_INCOMPATIBLE                        = 511,
    QMI_WDS_CALL_END_REASON_ALREADY_IN_TC                       = 512,
    QMI_WDS_CALL_END_REASON_USER_CALL_ORIG_DURING_GPS           = 513,
    QMI_WDS_CALL_END_REASON_USER_CALL_ORIG_DURING_SMS           = 514,
    QMI_WDS_CALL_END_REASON_NO_CDMA_SVC                         = 515,

    /* WCDMA/GSM call end reasons */
    QMI_WDS_CALL_END_REASON_CONF_FAILED                         = 1000,
    QMI_WDS_CALL_END_REASON_INCOM_REJ                           = 1001,
    QMI_WDS_CALL_END_REASON_NO_GW_SVC                           = 1002,
    QMI_WDS_CALL_END_REASON_NETWORK_END                         = 1003,
    QMI_WDS_CALL_END_REASON_LLC_SNDCP_FAILURE                   = 1004,
    QMI_WDS_CALL_END_REASON_INSUFFICIENT_RESOURCES              = 1005,
    QMI_WDS_CALL_END_REASON_OPTION_TEMP_OOO                     = 1006,
    QMI_WDS_CALL_END_REASON_NSAPI_ALREADY_USED                  = 1007,
    QMI_WDS_CALL_END_REASON_REGULAR_DEACTIVATION                = 1008,
    QMI_WDS_CALL_END_REASON_NETWORK_FAILURE                     = 1009,
    QMI_WDS_CALL_END_REASON_UMTS_REATTACH_REQ                   = 1010,
    QMI_WDS_CALL_END_REASON_PROTOCOL_ERROR                      = 1011,
    QMI_WDS_CALL_END_REASON_OPERATOR_DETERMINED_BARRING         = 1012,
    QMI_WDS_CALL_END_REASON_UNKNOWN_APN                         = 1013,
    QMI_WDS_CALL_END_REASON_UNKNOWN_PDP                         = 1014,
    QMI_WDS_CALL_END_REASON_GGSN_REJECT                         = 1015,
    QMI_WDS_CALL_END_REASON_ACTIVATION_REJECT                   = 1016,
    QMI_WDS_CALL_END_REASON_OPTION_NOT_SUPPORTED                = 1017,
    QMI_WDS_CALL_END_REASON_OPTION_UNSUBSCRIBED                 = 1018,
    QMI_WDS_CALL_END_REASON_QOS_NOT_ACCEPTED                    = 1019,
    QMI_WDS_CALL_END_REASON_TFT_SEMANTIC_ERROR                  = 1020,
    QMI_WDS_CALL_END_REASON_TFT_SYNTAX_ERROR                    = 1021,
    QMI_WDS_CALL_END_REASON_UNKNOWN_PDP_CONTEXT                 = 1022,
    QMI_WDS_CALL_END_REASON_FILTER_SEMANTIC_ERROR               = 1023,
    QMI_WDS_CALL_END_REASON_FILTER_SYNTAX_ERROR                 = 1024,
    QMI_WDS_CALL_END_REASON_PDP_WITHOUT_ACTIVE_TFT              = 1025,
    QMI_WDS_CALL_END_REASON_INVALID_TRANSACTION_ID              = 1026,
    QMI_WDS_CALL_END_REASON_MESSAGE_INCORRECT_SEMANTIC          = 1027,
    QMI_WDS_CALL_END_REASON_INVALID_MANDATORY_INFO              = 1028,
    QMI_WDS_CALL_END_REASON_MESSAGE_TYPE_UNSUPPORTED            = 1029,
    QMI_WDS_CALL_END_REASON_MSG_TYPE_NONCOMPATIBLE_STATE        = 1030,
    QMI_WDS_CALL_END_REASON_UNKNOWN_INFO_ELEMENT                = 1031,
    QMI_WDS_CALL_END_REASON_CONDITIONAL_IE_ERROR                = 1032,
    QMI_WDS_CALL_END_REASON_MSG_AND_PROTOCOL_STATE_UNCOMPATIBLE = 1033,
    QMI_WDS_CALL_END_REASON_APN_TYPE_CONFLICT                   = 1034,

    /* 1xEV-DO call end reasons */
    QMI_WDS_CALL_END_REASON_CD_GEN_OR_BUSY                      = 1500,
    QMI_WDS_CALL_END_REASON_CD_BILL_OR_AUTH                     = 1501,
    QMI_WDS_CALL_END_REASON_CHG_HDR                             = 1502,
    QMI_WDS_CALL_END_REASON_EXIT_HDR                            = 1503,
    QMI_WDS_CALL_END_REASON_HDR_NO_SESSION                      = 1504,
    QMI_WDS_CALL_END_REASON_HDR_ORIG_DURING_GPS_FIX             = 1505,
    QMI_WDS_CALL_END_REASON_HDR_CS_TIMEOUT                      = 1506,
    QMI_WDS_CALL_END_REASON_HDR_RELEASED_BY_CM                  = 1507
};

typedef uint16_t qmi_call_end_reason_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       status;
    uw_u8_t       reconfig_required;
} tlv_packet_service_status_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       num_instances;
} tlv_wds_profile_list_t;

typedef struct {
    uw_u8_t       profile_type;
    uw_u8_t       profile_index;
    uw_u8_t       profile_name_length;
} qmi_wds_profile_list_instance_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u32_t      curr_tx_rate;
    uw_u32_t      curr_rx_rate;
    uw_u32_t      max_tx_rate;
    uw_u32_t      max_rx_rate;
} tlv_wds_channel_rate_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u32_t      curr_tx_rate;
    uw_u32_t      curr_rx_rate;
} tlv_wds_channel_rate_event_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       traffic_class;
    uw_u32_t      max_uplink_bitrate;
    uw_u32_t      max_downlink_bitrate;
    uw_u32_t      guaranteed_uplink_bitrate;
    uw_u32_t      guaranteed_downlink_bitrate;
    uw_u8_t       qos_delivery_order;
    uw_u32_t      max_sdu_size;
    uw_u8_t       sdu_error_ratio;
    uw_u8_t       residual_ber_ratio;
    uw_u8_t       delivery_erroneous_sdus;
    uw_u32_t      transfer_delay;
    uw_u32_t      traffic_handling_priority;
} tlv_wds_umts_qos_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u32_t      precedence_class;
    uw_u32_t      delay_class;
    uw_u32_t      reliability_class;
    uw_u32_t      peak_throughput_class;
    uw_u32_t      mean_throughput_class;
} tlv_wds_gprs_qos_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       profile_type;
    uw_u8_t       profile_index;
} tlv_wds_profile_identifier_t;

#define QMI_AUTH_PAP    (1 << 0)
#define QMI_AUTH_CHAP   (1 << 1)

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       stats_interval; /* seconds */
    uw_u32_t      stats_bm;
} tlv_wds_stats_ind_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       current_nw;
    uw_u32_t      rat_mask;
    uw_u32_t      so_mask;
} tlv_wds_data_bearer_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u32_t      msec_lower;
    uw_u32_t      msec_upper;
} tlv_wds_call_duration_t;

/*
 * Device Management Service
 */

#define TLV_DMS_PIN_RETRIES_LEFT                        0x10
#define TLV_DMS_GET_STRING                              0x01
#define TLV_DMS_OPERATING_MODE                          0x01

#define QMI_DMS_RESET                                   0x0000

#define QMI_DMS_SET_EVENT_REPORT                        0x0001
#define TLV_DMS_SET_EVENT_REPORT_POWER_STATE            0x10
#define TLV_DMS_SET_EVENT_REPORT_BATTERY_LEVEL          0x11
#define TLV_DMS_SET_EVENT_REPORT_PIN_STATE              0x12

#define QMI_DMS_EVENT_REPORT_IND                        0x0001
#define TLV_DMS_EVENT_REPORT_IND_POWER_STATE            0x10
#define TLV_DMS_EVENT_REPORT_IND_PIN_1                  0x11
#define TLV_DMS_EVENT_REPORT_IND_PIN_2                  0x12

#define QMI_DMS_GET_DEVICE_CAP                          0x0020
#define TLV_DMS_GET_DEVICE_CAP                          0x01

#define QMI_DMS_GET_DEVICE_MFR                          0x0021
#define TLV_DMS_GET_DEVICE_MFR                          \
    TLV_DMS_GET_STRING

#define QMI_DMS_GET_DEVICE_MODEL_ID                     0x0022
#define TLV_DMS_GET_DEVICE_MODEL_ID                     \
    TLV_DMS_GET_STRING

#define QMI_DMS_GET_DEVICE_REV_ID                       0x0023
#define TLV_DMS_GET_DEVICE_REV_ID                       \
    TLV_DMS_GET_STRING

#define QMI_DMS_GET_MSISDN                              0x0024
#define TLV_DMS_GET_MSISDN                              \
    TLV_DMS_GET_STRING

#define QMI_DMS_GET_DEVICE_SERIAL_NUMBERS               0x0025
#define TLV_DMS_GET_DEVICE_SERIAL_NUMBERS_ESN           0x10
#define TLV_DMS_GET_DEVICE_SERIAL_NUMBERS_IMEI          0x11
#define TLV_DMS_GET_DEVICE_SERIAL_NUMBERS_MEID          0x12

#define QMI_DMS_GET_POWER_STATE                         0x0026
#define TLV_DMS_GET_POWER_STATE                         0x01

#define QMI_DMS_UIM_SET_PIN_PROTECTION                  0x0027
#define TLV_DMS_UIM_SET_PIN_PROTECTION                  0x01
#define TLV_DMS_UIM_SET_PIN_PROTECTION_RETRIES_LEFT     \
    TLV_DMS_PIN_RETRIES_LEFT

#define QMI_DMS_UIM_VERIFY_PIN                          0x0028
#define TLV_DMS_UIM_VERIFY_PIN                          0x01
#define TLV_DMS_UIM_VERIFY_PIN_RETRIES_LEFT             \
    TLV_DMS_PIN_RETRIES_LEFT

#define QMI_DMS_UIM_UNBLOCK_PIN                         0x0029
#define TLV_DMS_UIM_UNBLOCK_PIN                         0x01
#define TLV_DMS_UIM_UNBLOCK_PIN_RETRIES_LEFT            \
    TLV_DMS_PIN_RETRIES_LEFT

#define QMI_DMS_UIM_CHANGE_PIN                          0x002A
#define TLV_DMS_UIM_CHANGE_PIN                          0x01
#define TLV_DMS_UIM_CHANGE_PIN_RETRIES_LEFT             \
    TLV_DMS_PIN_RETRIES_LEFT

#define QMI_DMS_UIM_GET_PIN_STATUS                      0x002B
#define TLV_DMS_UIM_GET_PIN_STATUS_PIN_1                0x11
#define TLV_DMS_UIM_GET_PIN_STATUS_PIN_2                0x12

#define QMI_DMS_GET_DEVICE_HARDWARE_REV                 0x002C
#define TLV_DMS_GET_DEVICE_HARDWARE_REV                 \
    TLV_DMS_GET_STRING

#define QMI_DMS_GET_OPERATING_MODE                      0x002D
#define TLV_DMS_GET_OPERATING_MODE                      \
    TLV_DMS_OPERATING_MODE

#define QMI_DMS_SET_OPERATING_MODE                      0x002E
#define TLV_DMS_SET_OPERATING_MODE                      \
    TLV_DMS_OPERATING_MODE

/* The length constants include a terminating NULL */
#define QMI_ESN_LEN     12      /* 11 decimal digits */
#define QMI_IMEI_LEN    17      /* IMEI - 15 decimal digits */
                                /* IMEISV - 16 decimal digits */
#define QMI_MEID_LEN    18      /* 17 decimal digits */

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       esn[QMI_ESN_LEN];       /* Electronic Serial Number */
} tlv_dms_esn_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       imei[QMI_IMEI_LEN];     /* International Mobile Equipment
                                           Identity */
} tlv_dms_imei_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       meid[QMI_MEID_LEN];     /* Mobile Equipment Identifier */
} tlv_dms_meid_t;

#define QMI_PIN_STATUS_NOT_INITIALIZED          0
#define QMI_PIN_STATUS_ENABLED_NOT_VERIFIED     1
#define QMI_PIN_STATUS_ENABLED_VERIFIED         2
#define QMI_PIN_STATUS_DISABLED                 3
#define QMI_PIN_STATUS_BLOCKED                  4
#define QMI_PIN_STATUS_PERMANENTLY_BLOCKED      5
#define QMI_PIN_STATUS_PERMANENTLY_UNBLOCKED    6
#define QMI_PIN_STATUS_CHANGED                  7

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       status; /* One of the QMI_PIN_STATUS values */
    uw_u8_t       verify_retries_left;
    uw_u8_t       unblock_retries_left;
} tlv_pin_status_t;

#define QMI_PIN1                        1
#define QMI_PIN2                        2

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       pin_id;                 /* QMI_PIN1 or QMI_PIN2 */
    uw_u8_t       protection_setting;     /* 1 - enable, 0 - disable */
    uw_u8_t       pin_length;
} tlv_pin_protection_info_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       pin_id;                 /* QMI_PIN1 or QMI_PIN2 */
    uw_u8_t       pin_length;
} tlv_pin_value_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uint8_t     verify_retries_left;
    uint8_t     unblock_retries_left;
} tlv_pin_retries_left_t;

#define QMI_OP_MODE_ONLINE              0
#define QMI_OP_MODE_LOW_POWER           1
#define QMI_OP_MODE_FACTORY_TEST        2
#define QMI_OP_MODE_OFFLINE             3
#define QMI_OP_MODE_RESETTING           4
#define QMI_OP_MODE_SUTTING_DOWN        5

typedef uint8_t qmi_operating_mode_t;

typedef tlv_u8_t tlv_operating_mode_t;

#define QMI_POWER_SOURCE                (1 << 0)
#define QMI_POWER_BATTERY_CONNECTED     (1 << 1)
#define QMI_POWER_BATTERY_CHARGING      (1 << 2)
#define QMI_POWER_FAULT                 (1 << 3)

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       power_status; /* QMI_POWER_ bit mask */
    uw_u8_t       battery_lvl;  /* 0 - 100 */
} tlv_power_state_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       battery_lvl_lower_limit;
    uw_u8_t       battery_lvl_upper_limit;
} tlv_battery_lvl_report_t;

/*
 * Network Access Service
 */

#define QMI_NAS_RESET                           0x0000

#define QMI_NAS_ABORT                           0x0001
#define TLV_NAS_ABORT_TX_ID                     0x01

#define QMI_NAS_SET_EVENT_REPORT                0x0002
#define TLV_NAS_SIGNAL_STRENGTH_INDICATOR       0x10

#define QMI_NAS_EVENT_IND                       0x0002
#define TLV_NAS_EVENT_IND_SIGNAL_STRENGTH       0x10

#define QMI_NAS_GET_SIGNAL_STRENGTH             0x0020
#define TLV_NAS_SIGNAL_STRENGTH                 0x01
#define TLV_NAS_SIGNAL_STRENGTH_LIST            0x10

#define QMI_NAS_PERFORM_NETWORK_SCAN            0x0021
#define TLV_NAS_3GPP_NETWORK_INFORMATION        0x10

#define QMI_NAS_INITIATE_NETWORK_REGISTER       0x0022
#define TLV_NAS_REGISTER_ACTION                 0x01
#define TLV_NAS_MANUAL_NETWORK_REGISTER_INFO    0x10

#define QMI_NAS_INITIATE_ATTACH                 0x0023
#define TLV_NAS_PS_ATTACH_ACTION                0x10

#define QMI_NAS_GET_SERVING_SYSTEM              0x0024
#define QMI_NAS_SERVING_SYSTEM_IND              0x0024
#define TLV_NAS_SERVING_SYSTEM                  0x01
#define TLV_NAS_ROAMING_INDICATOR               0x10
#define TLV_NAS_DATA_SERVICE_CAPABILITY         0x11
#define TLV_NAS_CURRENT_PLMN                    0x12

#define QMI_NAS_GET_HOME_NETWORK                0x0025
#define TLV_NAS_HOME_NETWORK                    0x01

#define QMI_NAS_GET_PREFERRED_NETWORKS          0x0026
#define QMI_NAS_SET_PREFERRED_NETWORKS          0x0027
#define TLV_NAS_3GPP_PREFERRED_NETWORKS         0x10

#define QMI_NAS_GET_FORBIDDEN_NETWORKS          0x0028
#define QMI_NAS_SET_FORBIDDEN_NETWORKS          0x0029
#define TLV_NAS_3GPP_FORBIDDEN_NETWORKS         0x10

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u16_t      mobile_country_code;    /* MCC, 0-999 */
    uw_u16_t      mobile_network_code;    /* MNC, 0-999 */
    uw_u8_t       network_desc_length;
} tlv_mobile_network_t;

#define QMI_NAS_NOT_REGISTERED                  0
#define QMI_NAS_REGISTERED                      1
#define QMI_NAS_NOT_REGISTERED_SEARCHING        2
#define QMI_NAS_REGISTRATION_DENIED             3
#define QMI_NAS_REGISTRATION_UNKNOWN            4

typedef uint8_t qmi_registration_state_t;

#define QMI_DOMAIN_ATTACH_STATE_UNKNOWN         0
#define QMI_DOMAIN_ATTACHED                     1
#define QMI_DOMAIN_DETACHED                     2

typedef uint8_t qmi_domain_attach_state_t;

#define QMI_NETWORK_TYPE_UNKNOWN                0
#define QMI_NETWORK_TYPE_3GPP2                  1
#define QMI_NETWORK_TYPE_3GPP                   2

typedef uint8_t qmi_network_type_t;

#define QMI_RADIO_IF_NONE                       0
#define QMI_RADIO_IF_CDMA2000                   1
#define QMI_RADIO_IF_CDMA2000_HRPD              2
#define QMI_RADIO_IF_AMPS                       3
#define QMI_RADIO_IF_GSM                        4
#define QMI_RADIO_IF_UMTS                       5
#define QMI_RADIO_IF_LAST                       QMI_RADIO_IF_UMTS

typedef uint8_t qmi_radio_if_t;

#define QMI_ROAMING_INDICATOR_ROAMING           0
#define QMI_ROAMING_INDICATOR_HOME              1
#define QMI_ROAMING_INDICATOR_PARTNER           2

typedef uint8_t qmi_roaming_indicator_t;

#define QMI_DATA_CAPABILITY_GPRS                1
#define QMI_DATA_CAPABILITY_EDGE                2
#define QMI_DATA_CAPABILITY_HSDPA               3
#define QMI_DATA_CAPABILITY_HSUPA               4
#define QMI_DATA_CAPABILITY_WCDMA               5
#define QMI_DATA_CAPABILITY_LAST                QMI_DATA_CAPABILITY_WCDMA

typedef uint8_t qmi_data_capability_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       registration_state;
    uw_u8_t       cs_attach_state; /* circuit switch */
    uw_u8_t       ps_attach_state; /* packet switch */
    uw_u8_t       registered_network; /* 3GPP, 3GPP2 */
    uw_u8_t       radio_if_n;
} tlv_serving_system_t;

typedef tlv_u8_t tlv_roaming_indicator_t;
typedef tlv_u8_t tlv_data_capability_list_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       dbm;
    uw_u8_t       radio_if;
} tlv_signal_strength_t;

typedef tlv_u16_t tlv_signal_strength_list_t;

#define QMI_RSSI_THRESHOLD_MAX 5

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u8_t       report_signal_strength;
    uw_u8_t       rssi_thresholds_n;
    uw_u8_t       rssi_thresholds[QMI_RSSI_THRESHOLD_MAX];
} tlv_signal_strength_ind_t;

#define QMI_PS_ATTACH   1
#define QMI_PS_DETACH   2

typedef uint8_t         qmi_ps_attach_action_t;
typedef tlv_u8_t        tlv_ps_attach_action_t;

#define QMI_NETWORK_REGISTER_AUTOMATIC  1
#define QMI_NETWORK_REGISTER_MANUAL     2

typedef uint8_t         qmi_register_action_t;
typedef tlv_u8_t        tlv_register_action_t;

#define QMI_RADIO_ACCESS_GSM            4
#define QMI_RADIO_ACCESS_UMTS           5

typedef uint8_t         qmi_radio_access_tech_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u16_t      mobile_country_code;
    uw_u16_t      mobile_network_code;
    uw_u8_t       radio_access_tech;
} tlv_manual_network_register_info_t;

#define QMI_NETWORK_STATUS_UNKNOWN              (1 << 0)
#define QMI_NETWORK_STATUS_CURRENT_SERVING      (1 << 1)
#define QMI_NETWORK_STATUS_HOME                 (1 << 2)
#define QMI_NETWORK_STATUS_ROAM                 (1 << 3)
#define QMI_NETWORK_STATUS_FORBIDDEN            (1 << 4)
#define QMI_NETWORK_STATUS_NOT_FORBIDDEN        (1 << 5)
#define QMI_NETWORK_STATUS_PREFERRED            (1 << 6)
#define QMI_NETWORK_STATUS_NOT_PREFERRED        (1 << 7)

typedef uint8_t qmi_network_status_t;

typedef struct {
    uw_u8_t       type;
    uw_u16_t      length;
    uw_u16_t      num_network_info_instances;
} tlv_nas_network_scan_list_t;

typedef struct {
    uw_u16_t      mobile_country_code;    /* MCC, 0-999 */
    uw_u16_t      mobile_network_code;    /* MNC, 0-999 */
    uw_u8_t       network_status;
    uw_u8_t       network_desc_length;
} nas_network_scan_instance_t;

/*
 * Code-to-string macros
 */
#define qmi_registration_state_str(n) (                                 \
    n == QMI_NAS_NOT_REGISTERED ? "NOT REGISTERED" :                    \
    n == QMI_NAS_REGISTERED ? "REGISTERED" :                            \
    n == QMI_NAS_NOT_REGISTERED_SEARCHING ? "NOT REGISTERED SEARCHING" :\
    n == QMI_NAS_REGISTRATION_DENIED ? "REGISTERED DENIED" :            \
    n == QMI_NAS_REGISTRATION_UNKNOWN ? "REGISTRATION UNKNOWN" :        \
    "UNKNOWN")

#define qmi_attach_str(n) (                                             \
    n == QMI_DOMAIN_ATTACH_STATE_UNKNOWN ? "ATTACH STATE UNKNOWN" :     \
    n == QMI_DOMAIN_ATTACHED ? "ATTACHED" :                             \
    n == QMI_DOMAIN_DETACHED ? "DETACHED" :                             \
    "UNKNOWN")

#define qmi_roaming_str(n) (                                            \
    n == QMI_ROAMING_INDICATOR_ROAMING ? "ROAMING" :                    \
    n == QMI_ROAMING_INDICATOR_HOME ? "HOME" :                          \
    n == QMI_ROAMING_INDICATOR_PARTNER ? "PARTNER" :                    \
    "UNKNOWN")

#define qmi_connection_status_str(n) (                                  \
    n == QMI_CONN_STATUS_DISCONNECTED ? "DISCONNECTED" :                \
    n == QMI_CONN_STATUS_CONNECTED ? "CONNECTED" :                      \
    n == QMI_CONN_STATUS_SUSPENDED ? "SUSPENDED" :                      \
    n == QMI_CONN_STATUS_AUTHENTICATING ? "AUTHENTICATING" :            \
    "UNKNOWN")

#endif
