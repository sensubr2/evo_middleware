/* (c) 2011 Jungo Ltd. All Rights Reserved. Jungo Confidential */

#ifndef _QMI_INTERNAL_H_
#define _QMI_INTERNAL_H_

#include <config/config.h>

#define QMI_INTERNAL
#include <qmi.h>
#include <qmi_transport.h>

#include <jos/jos_mbuf.h>

#include <uw_host_cdc_qmi.h>
#include <qmi_kernel_api.h>
#include <port_net_dev.h>

/* mbuf wrappers */
#define j_m_get         m_get
#define j_m_gethdr      m_gethdr
#define j_m_getclr      m_getclr
#define j_m_get_flags   m_get_flags
#define j_m_reset       m_reset
#define j_m_free        m_free
#define j_m_freem       m_freem
#define j_m_adj         m_adj
#define j_m_cat         m_cat
#define j_m_prepend     m_prepend
#define j_m_split       m_split
#define j_m_copym       m_copym
#define j_m_copypacket  m_copypacket
#define j_m_copyback    m_copyback
#define j_m_copydata    m_copydata
#define j_m_length      m_length
#define j_m_dbg_dump    m_dbg_dump

/* QMI control point */
typedef struct {
    qmi_client_id_t             client_id;
    uint16_t                    tid;            /* last transaction id */
} qmi_cp_t;

struct qmi_request;

/* QMI Link */
struct qmi_link {
    LIST_ENTRY(qmi_link)        next;
    const qmi_transport_t       *tr;            /* transport layer */
    char                        name[64];

    bool_t                      enabled;

    struct {
        uint8_t                 host_link_id;
        uint8_t                 device_link_id;
    } qmi_link_id;

    qmi_cp_t                    ctl_cp;

    /* Array of service versions is stored once per physical link */
    qmi_svc_version_t           ver[QMI_SERVICE_LAST];
    uint8_t                     addendum_label[255];
    uint8_t                     addendum_label_length;

    TAILQ_HEAD(, qmi_request)   wait_queue;     /* queue of requests that wait
                                                 * for their responses */

    jtask_h                     rx_task;
    void                        *rx_buf;
    uint16_t                    rx_buf_len;
};

typedef LIST_HEAD(, qmi_link)   qmi_link_list_t;

typedef struct qmi_event_item {
    qmi_event_t                 event;
    TAILQ_ENTRY(qmi_event_item) next;
} qmi_event_item_t;

typedef TAILQ_HEAD(, qmi_event_item) qmi_event_queue_t;

/* Attach context for a link <-> application pair.
 * Each application attach() is called with a unique context. */
typedef struct qmi_la {
    LIST_ENTRY(qmi_la)          next;
    qmi_link_t                  *ql;

    /* Array of control points is stored per "link <-> application" pair */
    qmi_cp_t                    cp[QMI_SERVICE_LAST];
    qmi_event_queue_t           event_q;
    qmi_event_cb_t              event_cb;
    void                        *event_ctx;
    uint32_t                    event_bm;       /* registered events */

    uint32_t                    pkt_data_handle;
    struct qmi_request          *pending_start_req;
    struct qmi_request          *pending_network_scan_req;
} qmi_la_t;

typedef LIST_HEAD(, qmi_la)     qmi_la_list_t;

typedef struct qmi_request {
    jmsleep_h           wait;
    qmi_la_t            *qla;   /* set for any service except for CTL */
    qmi_link_t          *ql;
    uint16_t            tid;
    result_t            err;
    qmi_result_t        qmi_result;     /* obtained from TLV_RESPONSE_RESULT */
    qmi_error_t         qmi_error;      /* obtained from TLV_RESPONSE_RESULT */
    uint32_t            priv_flags;
    void                *priv;
    struct mbuf         *mreq;
    TAILQ_ENTRY(qmi_request) next;
} qmi_request_t;

typedef enum tagQmiState
{
    QMI_DISABLED,   /* QMI drivers are disabled */
    QMI_ENABLED     /* QMI drivers are up and running */
}QMI_STATE;
/* QMI Application Context */

typedef struct tagQmiAppContext
{
    uwh_cdc_dev_h       dev_ctx;         /* QMI CDC handle used for calling CDC APIs */
    qmi_link_t          *qmi_link;       /* QMI link handle to open the device's control point */
    uwh_qmi_ops_t       *ops;            /* Supported QMI CDC operations */
    qmi_la_h            qla;             /* QMI attach context pairing the link to the application */
    netdev_h            netdev_ctx;      /* Net Dev driver handle */
    qmi_svc_version_t   ver[QMI_SERVICE_LAST];     /* Array of service versions, stored once per physical link */
    bool_t              connected;       /* network connection state */
    QMI_STATE           dev_state;
}QMI_APP_CONTEXT;

#define QMI_REQ_TIMEOUT 5000 /* milliseconds */
#define QMI_NET_SCAN_TIMEOUT 180000 /* milliseconds */

/* Init/uninit */
result_t qmi_link_init(void);
void qmi_link_uninit(void);

result_t qmux_init(void);
void qmux_uninit(void);

result_t qmi_ctl_init(void);
void qmi_ctl_uninit(void);

result_t qmi_wds_init(void);
void qmi_wds_uninit(void);

#ifdef CONFIG_QMI_DMS
result_t qmi_dms_init(void);
void qmi_dms_uninit(void);
#endif

#ifdef CONFIG_QMI_NAS
result_t qmi_nas_init(void);
void qmi_nas_uninit(void);
#endif

/*
 * QMI CTL
 */
void qmi_ctl_input(qmi_link_t *ql, qmi_client_id_t client_id, uint16_t tid,
    qmi_request_t *req, struct mbuf *m);

result_t qmi_ctl_get_client_id(qmi_link_t *ql, qmi_svc_type_t svc_type,
    qmi_client_id_t *client_id);

result_t qmi_ctl_release_client_id(qmi_link_t *ql, qmi_svc_type_t svc_type,
    qmi_client_id_t client_id);

/*
 * QMI WDS
 */
void qmi_wds_input(qmi_link_t *ql, qmi_client_id_t client_id, uint16_t tid,
    qmi_request_t *req, struct mbuf *m);

result_t qmi_wds_set_event_report_req(qmi_request_t *req);

result_t qmi_wds_start_network_req(qmi_request_t *req, uint32_t param_bm,
    qmi_conn_param_t *p, const uint8_t *apn_name, const uint8_t *username,
    const uint8_t *password);

result_t qmi_wds_stop_network_req(qmi_request_t *req);

result_t qmi_wds_abort_req(qmi_request_t *req);

result_t qmi_wds_get_pkt_srvc_status_req(qmi_request_t *req);

result_t qmi_wds_get_current_channel_rate_req(qmi_request_t *req);

result_t qmi_wds_get_pkt_stats_req(qmi_request_t *req);

result_t qmi_wds_go_dormant_req(qmi_request_t *req);

result_t qmi_wds_create_profile_req(qmi_request_t *req,
    qmi_profile_t *profile, uint16_t profile_bm, uint8_t profile_type);

result_t qmi_wds_modify_profile_req(qmi_request_t *req,
    qmi_profile_t *profile, uint16_t profile_bm,
    qmi_profile_identifier_t *profile_id);

result_t qmi_wds_delete_profile_req(qmi_request_t *req,
    qmi_profile_identifier_t *profile_id);

result_t qmi_wds_get_profile_list_req(qmi_request_t *req);

result_t qmi_wds_get_profile_settings_req(qmi_request_t *req,
    qmi_profile_identifier_t *profile_id);

result_t qmi_wds_get_default_settings_req(qmi_request_t *req,
    uint8_t profile_type);

result_t qmi_wds_get_runtime_settings_req(qmi_request_t *req,
    uint32_t settings_bm);

result_t qmi_wds_get_call_duration_req(qmi_request_t *req);

result_t qmi_wds_get_current_data_bearer_req(qmi_request_t *req);

#ifdef CONFIG_QMI_DMS
/*
 * QMI DMS
 */

void qmi_dms_input(qmi_link_t *ql, qmi_client_id_t client_id, uint16_t tid,
    qmi_request_t *req, struct mbuf *m);

result_t qmi_dms_set_event_report(qmi_request_t *req);

result_t qmi_dms_get_device_mfr(qmi_request_t *req);

result_t qmi_dms_get_device_model_id(qmi_request_t *req);

result_t qmi_dms_get_device_rev_id(qmi_request_t *req);

result_t qmi_dms_get_msisdn(qmi_request_t *req);

result_t qmi_dms_get_device_hardware_rev(qmi_request_t *req);

result_t qmi_dms_get_device_serial_numbers(qmi_request_t *req);

result_t qmi_dms_uim_get_pin_status(qmi_request_t *req);

result_t qmi_dms_uim_set_pin_protection(qmi_request_t *req);

result_t qmi_dms_uim_verify_pin(qmi_request_t *req);

result_t qmi_dms_uim_unblock_pin(qmi_request_t *req);

result_t qmi_dms_uim_change_pin(qmi_request_t *req);

result_t qmi_dms_get_operating_mode(qmi_request_t *req);

result_t qmi_dms_set_operating_mode(qmi_request_t *req);
#endif

#ifdef CONFIG_QMI_NAS
/*
 * QMI NAS
 */

void qmi_nas_input(qmi_link_t *ql, qmi_client_id_t client_id, uint16_t tid,
    qmi_request_t *req, struct mbuf *m);

result_t qmi_nas_abort(qmi_request_t *req);

result_t qmi_nas_set_event_report(qmi_request_t *req);

result_t qmi_nas_get_home_network(qmi_request_t *req);

result_t qmi_nas_get_serving_system(qmi_request_t *req);

result_t qmi_nas_get_signal_strength(qmi_request_t *req);

result_t qmi_nas_initiate_network_register(qmi_request_t *req);

result_t qmi_nas_initiate_attach(qmi_request_t *req);

result_t qmi_nas_perform_network_scan(qmi_request_t *req);
#endif

/*
 * QMI service common
 */
result_t qmi_request_alloc(qmi_la_t *qla, qmi_link_t *ql,
    qmi_request_t **req_p);

void qmi_request_free(qmi_request_t *req);

void qmi_request_reuse(qmi_request_t *req);

result_t qmi_request_wait(qmi_request_t *req, uint32_t timeout);

void qmi_request_done(qmi_request_t *req, result_t err,
    qmi_result_t qmi_result, qmi_error_t qmi_error, void *priv,
    uint32_t priv_flags);

result_t qmi_request_send(qmi_request_t *req, qmi_svc_type_t svc_type,
    uint16_t msg_id, struct mbuf *m0);

result_t qmi_svc_response_result(struct mbuf *m, uint16_t *qmi_result,
    uint16_t *qmi_error);

void qmi_svc_event_notify(qmi_link_t *ql, qmi_svc_type_t svc_type,
    qmi_client_id_t client_id, const qmi_event_t *event);

void qmi_svc_nodata_resp(qmi_request_t *req, struct mbuf *m);

result_t qmi_svc_nodata_req(qmi_request_t *req, qmi_svc_type_t svc_type,
    uint16_t msg_id);

/*
 * QMUX
 */
result_t qmux_send(qmi_link_t *ql, qmi_svc_type_t svc_type,
    qmi_client_id_t client_id, struct mbuf *m, qmi_request_t *req);

void qmux_input(qmi_link_t *ql, struct mbuf *m);

void qmux_purge(qmi_link_t *ql, result_t err);

void qmux_request_free(qmi_link_t *ql, qmi_request_t *req);

/*
 * QMI link
 */
result_t qmi_link_msg_send(qmi_link_t *ql, qmi_request_t *req);
result_t qmi_host_link_id_new(uint8_t *id);

#ifdef DEBUG
void qmi_link_dump(const char *file, int_t line, qmi_link_t *ql);
void qmi_link_dump_all(const char *file, int_t line);
#endif

/*
 * QMI parse helpers
 */

struct mbuf *qmi_prepend_tlv_str(struct mbuf *m, uint8_t tlv_type,
    const char *str);

result_t qmi_trim_tlv_str(struct mbuf *m, char *str, uint16_t length,
    uint16_t *actual_length);

struct mbuf *qmi_prepend_tlv_u8(struct mbuf *m, uint8_t tlv_type,
    uint8_t val);

struct mbuf *qmi_prepend_tlv_u16(struct mbuf *m, uint8_t tlv_type,
    uint16_t val);

struct mbuf *qmi_prepend_tlv_u32(struct mbuf *m, uint8_t tlv_type,
    uint32_t val);

struct mbuf *qmi_prepend_tlv_netaddr(struct mbuf *m, uint8_t tlv_type,
    uint8_t *netaddr);

struct mbuf *qmi_prepend_tlv_umts_qos(struct mbuf *m, uint8_t tlv_type,
    umts_qos_t *umts);

result_t qmi_trim_tlv_umts_qos(struct mbuf *m, umts_qos_t *umts);

struct mbuf *qmi_prepend_tlv_gprs_qos(struct mbuf *m, uint8_t tlv_type,
    gprs_qos_t *gprs);

result_t qmi_trim_tlv_gprs_qos(struct mbuf *m, gprs_qos_t *gprs);

struct mbuf *qmi_prepend_tlv_profile_id(struct mbuf *m, uint8_t tlv_type,
    qmi_profile_identifier_t *profile_id);

struct mbuf *qmi_prepend_msg_header(struct mbuf *m, uint16_t msg_id);

result_t qmi_trim_msg_header(struct mbuf *m, uint16_t *msg_id);

result_t qmi_check_mandatory_tlvs(uint8_t type_mask, uint8_t mask_mandatory);

#define TLV_COPY(m, tlv)                                                \
    do {                                                                \
        /* Make sure 'm' has enough data to copy */                     \
        CHECK_MLEN((m), sizeof(tlv));                                   \
                                                                        \
        j_m_copydata((m), 0, sizeof(tlv), &(tlv));                      \
                                                                        \
        /* Verify tlv.length field */                                   \
        CHECK_MLEN((m), ua_get_le16((tlv).length) +                     \
            sizeof((tlv).type) + sizeof((tlv).length));                 \
                                                                        \
        j_m_adj(m, sizeof(tlv));                                        \
    } while (0)

#define CHECK_MLEN(m, size)                                             \
    do {                                                                \
        if (j_m_length(m) < (int32_t)(size))                            \
        {                                                               \
            err = UWE_PARAM;                               \
            goto Exit;                                                  \
        }                                                               \
        err = UWE_OK;                                        \
    } while(0)

/* Global variables */
extern qmi_link_list_t  qmi_link_list;
extern qmi_la_list_t    qmi_la_list;

#endif

