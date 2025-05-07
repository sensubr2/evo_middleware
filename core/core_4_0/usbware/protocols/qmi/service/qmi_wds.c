/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */

#include <qmi_internal.h>

#define qmi_wds_nodata_req(req, msg_id) qmi_svc_nodata_req(req, QMI_WDS, msg_id)
#define qmi_wds_send(req, msg_id, m) qmi_request_send(req, QMI_WDS, msg_id, m)

#define MK_VERSION(major, minor) ((((uint32_t)(major)) << 16) | (minor))

result_t qmi_wds_init(void)
{
    DECLARE_FNAME("qmi_wds_init");

    DBG_V(DQMI_WDS, ("%s: entered\n", fname));

    return UWE_OK;
}

void qmi_wds_uninit(void)
{
    DECLARE_FNAME("qmi_wds_uninit");

    DBG_V(DQMI_WDS, ("%s: entered\n", fname));
}

/* QMI_WDS_SET_EVENT_REPORT request */
result_t qmi_wds_set_event_report_req(qmi_request_t *req)
{
    struct mbuf                 *m, *m_tmp;
    uint32_t                    event_bm;
    qmi_set_event_params_t      *event_params;
    tlv_wds_stats_ind_t         tlv;
    uint8_t                     data_bearer;
    DECLARE_FNAME("qmi_wds_set_event_report_req");

    event_params = (qmi_set_event_params_t *)req->priv;
    event_bm = event_params->event_bm;

    m = j_m_gethdr(MT_DATA);
    if (!m)
        return UWE_NOMEM;

    /* Set data pointer to the end of buffer */
    M_ALIGN(m, 0);

    /* The initial length is zero. */
    m->m_pkt_len = m->m_len = 0;

    /* We set all the TLVs for this command, even though the TLVs are
     * optional */

    /* Channel rate events */
    m_tmp = qmi_prepend_tlv_u8(m,
        TLV_WDS_SET_EVENT_REPORT_CURRENT_CHANNEL_RATE,
        (event_bm & QMI_EV_CHANNEL_RATE) ? 1 : 0);
    if (!m_tmp)
        goto Error;
    m = m_tmp;

    /* Transfer statistics events: */
    m_tmp = j_m_prepend(m, sizeof(tlv));
    if (!m_tmp)
        goto Error;
    m = m_tmp;

    tlv.type = TLV_WDS_SET_EVENT_REPORT_TRANSFER_STATISTICS;
    ua_set_le16(tlv.length, sizeof(tlv.stats_interval) + sizeof(tlv.stats_bm));
    tlv.stats_interval = event_bm & QMI_EV_STATS ?
        event_params->stats_interval : 0;
    ua_set_le32(tlv.stats_bm, event_bm & QMI_EV_STATS ?
        (uint32_t)event_params->stats_bm : 0);

    j_m_copyback(m, 0, sizeof(tlv), &tlv);

    /* Data bearer technology event:
     * The TLV has changed from WDS version 1.4 onwards */
    if (MK_VERSION(req->ql->ver[QMI_WDS].major, req->ql->ver[QMI_WDS].minor) <
        MK_VERSION(1, 4))
    {
        data_bearer = TLV_WDS_SET_EVENT_REPORT_CURRENT_DATA_BEARER_V10;
    }
    else
    {
        data_bearer = TLV_WDS_SET_EVENT_REPORT_CURRENT_DATA_BEARER;
    }

    m_tmp = qmi_prepend_tlv_u8(m, data_bearer,
        (event_bm & QMI_EV_BEARER_TECH) ? 1 : 0);
    if (!m_tmp)
        goto Error;
    m = m_tmp;

    /* Dormancy status events: */
    m_tmp = qmi_prepend_tlv_u8(m,
        TLV_WDS_SET_EVENT_REPORT_DORMANCY_STATUS,
        (event_bm & QMI_EV_DORMANCY_STATUS) ? 1 : 0);
    if (!m_tmp)
        goto Error;
    m = m_tmp;

    return qmi_wds_send(req, QMI_WDS_SET_EVENT_REPORT, m);

Error:
    DBG_E(DQMI_WDS, ("%s: error\n", fname));
    j_m_freem(m);
    return UWE_NOMEM;
}

/* QMI_WDS_SET_EVENT_REPORT response */
static void qmi_wds_set_event_report_resp(qmi_request_t *req, struct mbuf *m)
{
    qmi_svc_nodata_resp(req, m);
}

/* QMI_WDS_EVENT_REPORT_IND */
static void qmi_wds_event_report_ind(qmi_link_t *ql, qmi_client_id_t client_id,
    struct mbuf *m)
{
    qmi_event_t         ev_rate;
    qmi_event_t         ev_stats;
    qmi_event_t         ev_bearer;
    qmi_event_t         ev_dormant;
    uint8_t             type;
    uint8_t             type_mask = 0;
    result_t            err = UWE_PARAM;
    DECLARE_FNAME("qmi_wds_event_report_ind");

    j_memset(&ev_rate, 0, sizeof(qmi_event_t));
    j_memset(&ev_stats, 0, sizeof(qmi_event_t));
    j_memset(&ev_bearer, 0, sizeof(qmi_event_t));
    j_memset(&ev_dormant, 0, sizeof(qmi_event_t));

    DBG_V(DQMI_WDS, ("%s: client_id %d, len %lu\n", fname, client_id,
        j_m_length(m)));

    /* Parse the message */
    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        /* statistics */
        case TLV_WDS_EVENT_REPORT_TX_PACKETS_OK:
            {
                tlv_u32_t tlv;

                TLV_COPY(m, tlv);
                ev_stats.u.stats.tx_ok_count = ua_get_le32(tlv.val);
                ev_stats.type = QMI_EV_STATS;
                DBG_V(DQMI_WDS, ("%s: TX OK\n", fname));
            }
            break;

        case TLV_WDS_EVENT_REPORT_RX_PACKETS_OK:
            {
                tlv_u32_t tlv;

                TLV_COPY(m, tlv);
                ev_stats.u.stats.rx_ok_count = ua_get_le32(tlv.val);
                ev_stats.type = QMI_EV_STATS;
                DBG_V(DQMI_WDS, ("%s: RX OK\n", fname));
            }
            break;

        case TLV_WDS_EVENT_REPORT_TX_PACKET_ERRORS:
            {
                tlv_u32_t tlv;

                TLV_COPY(m, tlv);
                ev_stats.u.stats.tx_err_count = ua_get_le32(tlv.val);
                ev_stats.type = QMI_EV_STATS;
                DBG_V(DQMI_WDS, ("%s: TX ERRORS\n", fname));
            }
            break;

        case TLV_WDS_EVENT_REPORT_RX_PACKET_ERRORS:
            {
                tlv_u32_t tlv;

                TLV_COPY(m, tlv);
                ev_stats.u.stats.rx_err_count = ua_get_le32(tlv.val);
                ev_stats.type = QMI_EV_STATS;
                DBG_V(DQMI_WDS, ("%s: RX ERRORS\n", fname));
            }
            break;

        case TLV_WDS_EVENT_REPORT_TX_OVERFLOWS:
            {
                tlv_u32_t tlv;

                TLV_COPY(m, tlv);
                ev_stats.u.stats.tx_ofl_count = ua_get_le32(tlv.val);
                ev_stats.type = QMI_EV_STATS;
                DBG_V(DQMI_WDS, ("%s: TX OVERFLOWS\n", fname));
            }
            break;

        case TLV_WDS_EVENT_REPORT_RX_OVERFLOWS:
            {
                tlv_u32_t tlv;

                TLV_COPY(m, tlv);
                ev_stats.u.stats.rx_ofl_count = ua_get_le32(tlv.val);
                ev_stats.type = QMI_EV_STATS;
                DBG_V(DQMI_WDS, ("%s: RX OVERFLOWS\n", fname));
            }
            break;

        /* channel rate */
        case TLV_WDS_EVENT_REPORT_CHANNEL_RATE:
            {
                tlv_wds_channel_rate_event_t tlv;

                TLV_COPY(m, tlv);

                ev_rate.u.rate.curr_tx_rate = ua_get_le32(tlv.curr_tx_rate);
                ev_rate.u.rate.curr_rx_rate = ua_get_le32(tlv.curr_rx_rate);
                ev_rate.type = QMI_EV_CHANNEL_RATE;
                DBG_V(DQMI_WDS, ("%s: CHANNEL RATE\n", fname));
            }
            break;

        /* data bearer 1.0 */
        case TLV_WDS_EVENT_REPORT_DATA_BEARER:
            {
                tlv_u8_t tlv;

                TLV_COPY(m, tlv);
                ev_bearer.u.bearer_10 = tlv.val;
                ev_bearer.type = QMI_EV_BEARER_TECH;
                DBG_V(DQMI_WDS, ("%s: DATA BEARER 1.0\n", fname));
            }
            break;

        /* dormancy */
        case TLV_WDS_EVENT_REPORT_DORMANCY_STATUS:
            {
                tlv_u8_t tlv;

                TLV_COPY(m, tlv);
                ev_dormant.u.dormant = tlv.val;
                ev_dormant.type = QMI_EV_DORMANCY_STATUS;
                DBG_V(DQMI_WDS, ("%s: DORMANCY\n", fname));
            }
            break;

        /* data bearer 1.4 */
        case TLV_WDS_EVENT_REPORT_CURRENT_DATA_BEARER:
            {
                tlv_wds_data_bearer_t tlv;

                TLV_COPY(m, tlv);
                ev_bearer.u.bearer.current_nw = tlv.current_nw;
                ev_bearer.u.bearer.rat_mask = ua_get_le32(tlv.rat_mask);
                ev_bearer.u.bearer.so_mask = ua_get_le32(tlv.so_mask);
                ev_bearer.type = QMI_EV_BEARER_TECH;
                DBG_V(DQMI_WDS, ("%s: DATA BEARER 1.4\n", fname));
            }
            break;

        default:
            err = UWE_PARAM;
            goto Exit;
        }

        type_mask |= type;
    }

    if (type_mask)
        err = UWE_OK;

Exit:
    j_m_freem(m);

    if (err)
    {
        DBG_E(DQMI_WDS, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));
        return;
    }

    /* Dispatch the event(s) data to the relevant waiters */
    if (ev_stats.type)
        qmi_svc_event_notify(ql, QMI_WDS, client_id, &ev_stats);
    if (ev_rate.type)
        qmi_svc_event_notify(ql, QMI_WDS, client_id, &ev_rate);
    if (ev_bearer.type)
        qmi_svc_event_notify(ql, QMI_WDS, client_id, &ev_bearer);
    if (ev_dormant.type)
        qmi_svc_event_notify(ql, QMI_WDS, client_id, &ev_dormant);
}

result_t qmi_wds_start_network_req(qmi_request_t *req, uint32_t param_bm,
    qmi_conn_param_t *p, const uint8_t *apn_name, const uint8_t *username,
    const uint8_t *password)
{
    struct mbuf *m, *m_tmp;
    DECLARE_FNAME("qmi_wds_start_network_req");

    DBG_V(DQMI_WDS, ("%s: entered, req %p\n", fname, req));

    m = j_m_gethdr(MT_DATA);
    if (!m)
        return UWE_NOMEM;

    /* Set data pointer to the end of buffer */
    M_ALIGN(m, 0);

    /* All TLV's are optional, the initial length is zero. */
    m->m_pkt_len = m->m_len = 0;

    if (param_bm && p)
    {
        if (param_bm & QMI_CONN_TECH_PREF)
        {
            m_tmp = qmi_prepend_tlv_u8(m,
                TLV_WDS_START_NETWORK_TECHNOLOGY, p->tech_pref);
            if (!m_tmp)
                goto Error;
            m = m_tmp;
        }

        if (param_bm & QMI_CONN_PROFILE_INDEX)
        {
            m_tmp = qmi_prepend_tlv_u8(m,
                TLV_WDS_START_NETWORK_PROFILE_IDENTIFIER, p->profile_index);
            if (!m_tmp)
                goto Error;
            m = m_tmp;
        }

        if (param_bm & QMI_CONN_PRIMARY_DNS_PREF)
        {
            m_tmp = qmi_prepend_tlv_netaddr(m,
                TLV_WDS_START_NETWORK_PRIMARY_DNS_ADDRESS, p->primary_dns_pref);
            if (!m_tmp)
                goto Error;
            m = m_tmp;
        }

        if (param_bm & QMI_CONN_SECONDARY_DNS_PREF)
        {
            m_tmp = qmi_prepend_tlv_netaddr(m,
                TLV_WDS_START_NETWORK_SECONDARY_DNS_ADDRESS,
                p->secondary_dns_pref);
            if (!m_tmp)
                goto Error;
            m = m_tmp;
        }

        if (param_bm & QMI_CONN_PRIMARY_NBNS_PREF)
        {
            m_tmp = qmi_prepend_tlv_netaddr(m,
                TLV_WDS_START_NETWORK_PRIMARY_NBNS_ADDRESS,
                p->primary_nbns_pref);
            if (!m_tmp)
                goto Error;
            m = m_tmp;
        }

        if (param_bm & QMI_CONN_SECONDARY_NBNS_PREF)
        {
            m_tmp = qmi_prepend_tlv_netaddr(m,
                TLV_WDS_START_NETWORK_SECONDARY_NBNS_ADDRESS,
                p->secondary_nbns_pref);
            if (!m_tmp)
                goto Error;
            m = m_tmp;
        }

        if (param_bm & QMI_CONN_IP_ADDRESS_PREF)
        {
            m_tmp = qmi_prepend_tlv_netaddr(m,
                TLV_WDS_START_NETWORK_IP_ADDRESS, p->ipv4_addr_pref);
            if (!m_tmp)
                goto Error;
            m = m_tmp;
        }

        if (param_bm & QMI_CONN_AUTHENTICATION_PREF)
        {
            m_tmp = qmi_prepend_tlv_u8(m,
                TLV_WDS_START_NETWORK_AUTHENTICATION, p->auth_pref);
            if (!m_tmp)
                goto Error;
            m = m_tmp;
        }
    }

    if (apn_name[0])
    {
        m_tmp = qmi_prepend_tlv_str(m, TLV_WDS_START_NETWORK_APN,
            (const char *)apn_name);
        if (!m_tmp)
            goto Error;
        m = m_tmp;
    }

    if (username[0])
    {
        m_tmp = qmi_prepend_tlv_str(m, TLV_WDS_START_NETWORK_USERNAME,
            (const char *)username);
        if (!m_tmp)
            goto Error;
        m = m_tmp;
    }

    if (password[0])
    {
        m_tmp = qmi_prepend_tlv_str(m, TLV_WDS_START_NETWORK_PASSWORD,
            (const char *)password);
        if (!m_tmp)
            goto Error;
        m = m_tmp;
    }

    return qmi_wds_send(req, QMI_WDS_START_NETWORK_INTERFACE, m);

Error:
    j_m_freem(m);
    return UWE_NOMEM;
}

static void qmi_wds_start_network_resp(qmi_request_t *req, struct mbuf *m)
{
    uint32_t                    pkt_data_handle = 0;
    qmi_call_end_reason_t       call_end_reason = 0;
    uint8_t                     type;
    uint8_t                     type_mask = 0;
    result_t                    err = UWE_PARAM;
    qmi_result_t                qmi_result = QMI_RESULT_SUCCESS;
    qmi_error_t                 qmi_error = QMI_ERR_NONE;
    DECLARE_FNAME("qmi_wds_start_network_resp");

    DBG_V(DQMI_WDS, ("%s: entered, req %p\n", fname, req));

    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_WDS_START_NETWORK_PACKET_DATA_HANDLE:
            {
                tlv_packet_data_handle_t tlv;

                TLV_COPY(m, tlv);

                pkt_data_handle = ua_get_le32(tlv.pkt_data_handle);

                break;
            }
        case TLV_RESPONSE_RESULT:
            {
                err = qmi_svc_response_result(m, &qmi_result, &qmi_error);
               /* 80-VB816-5 F, Section 3.5.3:
                 * If the Result TLV indicates failure and the qmi_error field
                 * is set to QMI_ERR_CALL_FAILED, the Call End Reason optional
                 * TLV will be included with the response */
                if (err && (qmi_error != QMI_ERR_CALL_FAILED))
                    goto Exit;
                break;
            }
        case TLV_WDS_START_NETWORK_CALL_END_REASON:
            {
                tlv_call_end_reason_t tlv;

                TLV_COPY(m, tlv);

                call_end_reason = ua_get_le16(tlv.call_end_reason);
                break;
            }
        default:
            err = UWE_PARAM;
            goto Exit;
        }

        type_mask |= type;
    }

    err = qmi_check_mandatory_tlvs(type_mask,
        TLV_WDS_START_NETWORK_PACKET_DATA_HANDLE | TLV_RESPONSE_RESULT);

Exit:
    j_m_freem(m);

    if (err)
    {
        DBG_E(DQMI_WDS, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));
    }
    else
    {
        DBG_V(DQMI_WDS, ("%s: done, pkt_data_handle 0x%08lx, call_end_reason"
            " %d\n", fname, pkt_data_handle, call_end_reason));
    }

    qmi_request_done(req, err, qmi_result, qmi_error,
        (void *)(j_size_t)pkt_data_handle, call_end_reason);
}

result_t qmi_wds_stop_network_req(qmi_request_t *req)
{
    struct mbuf *m, *m_tmp;
    uint32_t pkt_data_handle = *(uint32_t *)req->priv;
    DECLARE_FNAME("qmi_wds_stop_network_req");

    DBG_V(DQMI_WDS, ("%s: entered, req %p, pkt_data_handle 0x%lx\n", fname,
        req, pkt_data_handle));

    m = j_m_gethdr(MT_DATA);
    if (!m)
        return UWE_NOMEM;

    /* Set data pointer to the end of buffer */
    M_ALIGN(m, 0);

    m->m_pkt_len = m->m_len = 0;

    m_tmp = qmi_prepend_tlv_u32(m, TLV_WDS_STOP_NETWORK_PACKET_DATA_HANDLE,
        pkt_data_handle);
    if (!m_tmp)
        goto Error;
    m = m_tmp;

    return qmi_wds_send(req, QMI_WDS_STOP_NETWORK_INTERFACE, m);

Error:
    j_m_freem(m);
    return UWE_NOMEM;
}

static void qmi_wds_stop_network_resp(qmi_request_t *req, struct mbuf *m)
{
    qmi_svc_nodata_resp(req, m);
}

result_t qmi_wds_abort_req(qmi_request_t *req)
{
    struct mbuf         *m, *m_tmp;
    qmi_request_t       *req_to_abort = (qmi_request_t *)req->priv;
    DECLARE_FNAME("qmi_wds_abort_req");

    DBG_V(DQMI_WDS, ("%s: entered, req %p\n", fname, req));

    m = j_m_gethdr(MT_DATA);
    if (!m)
        return UWE_NOMEM;

    /* Set data pointer to the end of buffer */
    M_ALIGN(m, 0);

    m->m_pkt_len = m->m_len = 0;

    m_tmp = qmi_prepend_tlv_u16(m, TLV_WDS_ABORT_TX_ID, req_to_abort->tid);
    if (!m_tmp)
        goto Error;
    m = m_tmp;

    return qmi_wds_send(req, QMI_WDS_ABORT, m);

Error:
    j_m_freem(m);
    return UWE_NOMEM;
}

static void qmi_wds_abort_resp(qmi_request_t *req, struct mbuf *m)
{
    qmi_svc_nodata_resp(req, m);
}

static void qmi_wds_pkt_srvc_status_ind(qmi_link_t *ql,
    qmi_client_id_t client_id, struct mbuf *m)
{
    qmi_event_t         event;
    uint8_t             type;
    uint8_t             type_mask = 0;
    result_t            err = UWE_PARAM;
    DECLARE_FNAME("qmi_wds_pkt_srvc_status_ind");

    j_memset(&event, 0, sizeof(event));

    event.type = QMI_EV_CONN_STATUS;

    DBG_V(DQMI_WDS, ("%s: client_id %d, len %lu, mandatory tlv size %u\n",
        fname, client_id, j_m_length(m),
        (unsigned int)sizeof(tlv_packet_service_status_t)));

    /* Parse the message */
    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_WDS_PKT_SRVC_STATUS_IND:
            {
                tlv_packet_service_status_t tlv;

                TLV_COPY(m, tlv);

                event.u.conn_status_ind.conn_status = tlv.status;
                event.u.conn_status_ind.reconfig_required =
                    tlv.reconfig_required;

                DBG_I(DQMI_WDS, ("%s: status %d, reconfig_required %d, len "
                    "%lu\n", fname, event.u.conn_status_ind.conn_status,
                    event.u.conn_status_ind.reconfig_required, j_m_length(m)));
                break;
            }
        case TLV_WDS_GET_PKT_SRVC_STATUS_CALL_END_REASON:
            {
                tlv_call_end_reason_t tlv;

                TLV_COPY(m, tlv);

                event.u.conn_status_ind.call_end_reason =
                    ua_get_le16(tlv.call_end_reason);
                break;
            }
        default:
            err = UWE_PARAM;
            goto Exit;
        }

        type_mask |= type;
    }

    err = qmi_check_mandatory_tlvs(type_mask, TLV_WDS_PKT_SRVC_STATUS_IND);

Exit:
    j_m_freem(m);

    if (err)
    {
        DBG_E(DQMI_WDS, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));
        return;
    }

    /* Dispatch the event data to the relevant waiters */
    qmi_svc_event_notify(ql, QMI_WDS, client_id, &event);
}

/* QMI_WDS_GET_PKT_SRVC_STATUS request */
result_t qmi_wds_get_pkt_srvc_status_req(qmi_request_t *req)
{
    return qmi_wds_nodata_req(req, QMI_WDS_GET_PKT_SRVC_STATUS);
}

/* QMI_WDS_GET_PKT_SRVC_STATUS response */
static void qmi_wds_get_pkt_srvc_status_resp(qmi_request_t *req,
    struct mbuf *m)
{
    qmi_conn_status_t   *conn_status;
    uint8_t             type;
    uint8_t             type_mask = 0;
    result_t            err = UWE_PARAM;
    qmi_result_t        qmi_result = QMI_RESULT_SUCCESS;
    qmi_error_t         qmi_error = QMI_ERR_NONE;
    DECLARE_FNAME("qmi_wds_get_pkt_srvc_status_resp");

    DBG_V(DQMI_WDS, ("%s: entered, req %p\n", fname, req));

    conn_status = (qmi_conn_status_t *)req->priv;

    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_WDS_GET_PKT_SRVC_STATUS:
            {
                tlv_conn_status_t tlv;

                TLV_COPY(m, tlv);
                *conn_status = tlv.val;
                DBG_V(DQMI_WDS, ("%s: conn_status %u\n", fname, tlv.val));
            }
            break;

        case TLV_RESPONSE_RESULT:
            err = qmi_svc_response_result(m, &qmi_result, &qmi_error);
            break;

        default:
            err = UWE_PARAM;
            break;
        }

        if (err)
            goto Exit;

        type_mask |= type;
    }

    err = qmi_check_mandatory_tlvs(type_mask,
        TLV_WDS_GET_PKT_SRVC_STATUS | TLV_RESPONSE_RESULT);

Exit:
    j_m_freem(m);

    if (err)
        DBG_E(DQMI_WDS, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));
    else
        DBG_V(DQMI_WDS, ("%s: done\n", fname));

    qmi_request_done(req, err, qmi_result, qmi_error, req->priv, 0);
}

/* QMI_WDS_GET_CURRENT_CHANNEL_RATE request */
result_t qmi_wds_get_current_channel_rate_req(qmi_request_t *req)
{
    return qmi_wds_nodata_req(req, QMI_WDS_GET_CURRENT_CHANNEL_RATE);
}

/* QMI_WDS_GET_CURRENT_CHANNEL_RATE response */
static void qmi_wds_get_current_channel_rate_resp(qmi_request_t *req,
    struct mbuf *m)
{
    uint8_t             type;
    uint8_t             type_mask = 0;
    result_t            err = UWE_PARAM;
    qmi_result_t        qmi_result = QMI_RESULT_SUCCESS;
    qmi_error_t         qmi_error = QMI_ERR_NONE;
    DECLARE_FNAME("qmi_wds_get_current_channel_rate_resp");

    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_WDS_GET_CURRENT_CHANNEL_RATE:
            {
                qmi_channel_rate_t      *rate;
                tlv_wds_channel_rate_t  tlv;

                TLV_COPY(m, tlv);

                rate = (qmi_channel_rate_t *)req->priv;
                rate->curr_tx_rate = ua_get_le32(tlv.curr_tx_rate);
                rate->curr_rx_rate = ua_get_le32(tlv.curr_rx_rate);
                rate->max_tx_rate = ua_get_le32(tlv.max_tx_rate);
                rate->max_rx_rate = ua_get_le32(tlv.max_rx_rate);

                break;
            }
        case TLV_RESPONSE_RESULT:
            {
                err = qmi_svc_response_result(m, &qmi_result, &qmi_error);
                if (err)
                    goto Exit;
                break;
            }
        default:
            err = UWE_PARAM;
            goto Exit;
        }

        type_mask |= type;
    }

    err = qmi_check_mandatory_tlvs(type_mask,
        TLV_WDS_GET_CURRENT_CHANNEL_RATE | TLV_RESPONSE_RESULT);

Exit:
    j_m_freem(m);

    DBG_IF(err)
        DBG_E(DQMI_WDS, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));

    qmi_request_done(req, err, qmi_result, qmi_error, req->priv, 0);
}

/* QMI_WDS_GO_DORMANT request */
result_t qmi_wds_go_dormant_req(qmi_request_t *req)
{
    return qmi_wds_nodata_req(req, QMI_WDS_GO_DORMANT);
}

/* QMI_WDS_GO_DORMANT response */
static void qmi_wds_go_dormant_resp(qmi_request_t *req, struct mbuf *m)
{
    qmi_svc_nodata_resp(req, m);
}

/* QMI_WDS_GET_PKT_STATISTICS request */
result_t qmi_wds_get_pkt_stats_req(qmi_request_t *req)
{
    struct mbuf *m, *m_tmp;
    uint32_t stats_bm = (uint32_t)req->priv_flags;
    DECLARE_FNAME("qmi_wds_get_pkt_stats_req");

    DBG_V(DQMI_WDS, ("%s: entered, req %p, stats_bm 0x%8lx\n", fname, req,
        stats_bm));

    m = j_m_gethdr(MT_DATA);
    if (!m)
        return UWE_NOMEM;

    /* Set data pointer to the end of buffer */
    M_ALIGN(m, 0);

    m->m_pkt_len = m->m_len = 0;

    m_tmp = qmi_prepend_tlv_u32(m, TLV_WDS_GET_PKT_STATISTICS, stats_bm);
    if (!m_tmp)
        goto Error;
    m = m_tmp;

    return qmi_wds_send(req, QMI_WDS_GET_PKT_STATISTICS, m);

Error:
    DBG_E(DQMI_WDS, ("%s: error preparing request\n", fname));
    j_m_freem(m);
    return UWE_NOMEM;
}

/* QMI_WDS_GET_PKT_STATISTICS response */
static void qmi_wds_get_pkt_stats_resp(qmi_request_t *req,
    struct mbuf *m)
{
    qmi_conn_stats_t    *stats = (qmi_conn_stats_t *)req->priv;
    uint8_t             type;
    uint8_t             type_mask = 0;
    result_t            err = UWE_PARAM;
    qmi_result_t        qmi_result = QMI_RESULT_SUCCESS;
    qmi_error_t         qmi_error = QMI_ERR_NONE;
    DECLARE_FNAME("qmi_wds_get_pkt_stats_resp");

    if (!stats)
    {
        err = UWE_INVAL;
        goto Exit;
    }

    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_RESPONSE_RESULT:
            {
                err = qmi_svc_response_result(m, &qmi_result, &qmi_error);
                if (err)
                    goto Exit;
            }
            break;

        case TLV_WDS_GET_PKT_STATISTICS_TX_PACKETS_OK:
            {
                tlv_u32_t tlv;

                TLV_COPY(m, tlv);
                stats->tx_ok_count = ua_get_le32(tlv.val);
                DBG_V(DQMI_WDS, ("%s: TX OK: %ld\n", fname,
                    (int32_t)stats->tx_ok_count));
            }
            break;

        case TLV_WDS_GET_PKT_STATISTICS_RX_PACKETS_OK:
            {
                tlv_u32_t tlv;

                TLV_COPY(m, tlv);
                stats->rx_ok_count = ua_get_le32(tlv.val);
                DBG_V(DQMI_WDS, ("%s: RX OK: %ld\n", fname,
                    (int32_t)stats->rx_ok_count));
            }
            break;

        case TLV_WDS_GET_PKT_STATISTICS_TX_PACKET_ERRORS:
            {
                tlv_u32_t tlv;

                TLV_COPY(m, tlv);
                stats->tx_err_count = ua_get_le32(tlv.val);
                DBG_V(DQMI_WDS, ("%s: TX ERRORS: %ld\n", fname,
                    (int32_t)stats->tx_err_count));
            }
            break;

        case TLV_WDS_GET_PKT_STATISTICS_RX_PACKET_ERRORS:
            {
                tlv_u32_t tlv;

                TLV_COPY(m, tlv);
                stats->rx_err_count = ua_get_le32(tlv.val);
                DBG_V(DQMI_WDS, ("%s: RX ERRORS: %ld\n", fname,
                    (int32_t)stats->rx_err_count));
            }
            break;

        case TLV_WDS_GET_PKT_STATISTICS_TX_OVERFLOWS:
            {
                tlv_u32_t tlv;

                TLV_COPY(m, tlv);
                stats->tx_ofl_count = ua_get_le32(tlv.val);
                DBG_V(DQMI_WDS, ("%s: TX OVERFLOWS: %ld\n", fname,
                    (int32_t)stats->tx_ofl_count));
            }
            break;

        case TLV_WDS_GET_PKT_STATISTICS_RX_OVERFLOWS:
            {
                tlv_u32_t tlv;

                TLV_COPY(m, tlv);
                stats->rx_ofl_count = ua_get_le32(tlv.val);
                DBG_V(DQMI_WDS, ("%s: RX OVERFLOWS: %ld\n", fname,
                    (int32_t)stats->rx_ofl_count));
            }
            break;

        default:
            err = UWE_PARAM;
            goto Exit;
        }

        type_mask |= type;
    }

    err = qmi_check_mandatory_tlvs(type_mask, TLV_RESPONSE_RESULT);

Exit:
    j_m_freem(m);

    DBG_IF(err)
        DBG_E(DQMI_WDS, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));

    qmi_request_done(req, err, qmi_result, qmi_error, stats, 0);
}

result_t qmi_wds_write_profile_req(qmi_request_t *req,
    qmi_profile_t *profile, uint16_t profile_bm,
    qmi_profile_identifier_t *profile_id, bool_t is_new)
{
    struct mbuf *m, *m_tmp;
    DECLARE_FNAME("qmi_wds_write_profile_req");

    DBG_V(DQMI_WDS, ("%s: entered, req %p\n", fname, req));

    if (!profile)
        return UWE_INVAL;

    m = j_m_gethdr(MT_DATA);
    if (!m)
        return UWE_NOMEM;

    /* Set data pointer to the end of buffer */
    M_ALIGN(m, 0);

    /* All TLV's except for type/id are optional, the initial length is zero. */
    m->m_pkt_len = m->m_len = 0;

    if (is_new)
    {
        DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_TYPE 0x%02x\n", fname,
            profile_id->profile_type));
        m_tmp = qmi_prepend_tlv_u8(m, TLV_WDS_CREATE_PROFILE_TYPE,
            profile_id->profile_type);
    }
    else
    {
        DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_ID (0x%02x:0x%02x)\n", fname,
            profile_id->profile_type, profile_id->profile_index));
        m_tmp = qmi_prepend_tlv_profile_id(m, TLV_WDS_MODIFY_PROFILE_IDENTIFIER,
            profile_id);
    }

    if (!m_tmp)
        goto Error;
    m = m_tmp;

    if (profile_bm)
    {
        if (profile_bm & QMI_PROFILE_NAME)
        {
            DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_NAME %s\n", fname,
                (const char *)profile->profile_name));
            m_tmp = qmi_prepend_tlv_str(m, TLV_WDS_CREATE_PROFILE_NAME,
                (const char *)profile->profile_name);
            if (!m_tmp)
                goto Error;
            m = m_tmp;
        }

        if (profile_bm & QMI_PROFILE_PDP_TYPE)
        {
            DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_PDP_TYPE 0x%02x\n", fname,
                profile->pdp_type));
            m_tmp = qmi_prepend_tlv_u8(m, TLV_WDS_CREATE_PROFILE_PDP_TYPE,
                profile->pdp_type);
            if (!m_tmp)
                goto Error;
            m = m_tmp;
        }

        if (profile_bm & QMI_PROFILE_APN_NAME)
        {
            DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_APN_NAME %s\n", fname,
                (const char *)profile->apn_name));
            m_tmp = qmi_prepend_tlv_str(m, TLV_WDS_CREATE_PROFILE_APN,
                (const char *)profile->apn_name);
            if (!m_tmp)
                goto Error;
            m = m_tmp;
        }

        if (profile_bm & QMI_PROFILE_PRIMARY_DNS_PREF)
        {
            DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_PRIMARY_DNS_PREF\n", fname));
            m_tmp = qmi_prepend_tlv_netaddr(m,
                TLV_WDS_CREATE_PROFILE_PRIMARY_DNS_IPV4_ADDR,
                profile->primary_dns_pref);
            if (!m_tmp)
                goto Error;
            m = m_tmp;
        }

        if (profile_bm & QMI_PROFILE_SECONDARY_DNS_PREF)
        {
            DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_SECONDARY_DNS_PREF\n", fname));
            m_tmp = qmi_prepend_tlv_netaddr(m,
                TLV_WDS_CREATE_PROFILE_SECONDARY_DNS_IPV4_ADDR,
                profile->secondary_dns_pref);
            if (!m_tmp)
                goto Error;
            m = m_tmp;
        }

        if (profile_bm & QMI_PROFILE_UMTS_QOS_REQ)
        {
            DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_UMTS_QOS_REQ\n", fname));
            m_tmp = qmi_prepend_tlv_umts_qos(m,
                TLV_WDS_CREATE_PROFILE_UMTS_REQUESTED_QOS,
                &profile->umts_qos_requested);
            if (!m_tmp)
                goto Error;
            m = m_tmp;
        }

        if (profile_bm & QMI_PROFILE_UMTS_QOS_MIN)
        {
            DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_UMTS_QOS_MIN\n", fname));
            m_tmp = qmi_prepend_tlv_umts_qos(m,
                TLV_WDS_CREATE_PROFILE_UMTS_MINIMUM_QOS,
                &profile->umts_qos_minimum);
            if (!m_tmp)
                goto Error;
            m = m_tmp;
        }

        if (profile_bm & QMI_PROFILE_GPRS_QOS_REQ)
        {
            DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_GPRS_QOS_REQ\n", fname));
            m_tmp = qmi_prepend_tlv_gprs_qos(m,
                TLV_WDS_CREATE_PROFILE_GPRS_REQUESTED_QOS,
                &profile->gprs_qos_requested);
            if (!m_tmp)
                goto Error;
            m = m_tmp;
        }

        if (profile_bm & QMI_PROFILE_GPRS_QOS_MIN)
        {
            DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_GPRS_QOS_MIN\n", fname));
            m_tmp = qmi_prepend_tlv_gprs_qos(m,
                TLV_WDS_CREATE_PROFILE_GPRS_MINIMUM_QOS,
                &profile->gprs_qos_minimum);
            if (!m_tmp)
                goto Error;
            m = m_tmp;
        }

        if (profile_bm & QMI_PROFILE_USERNAME)
        {
            DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_USERNAME %s\n", fname,
                (const char *)profile->username));
            m_tmp = qmi_prepend_tlv_str(m, TLV_WDS_CREATE_PROFILE_USERNAME,
                (const char *)profile->username);
            if (!m_tmp)
                goto Error;
            m = m_tmp;
        }

        if (profile_bm & QMI_PROFILE_PASSWORD)
        {
            DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_PASSWORD %s\n", fname,
                (const char *)profile->password));
            m_tmp = qmi_prepend_tlv_str(m, TLV_WDS_CREATE_PROFILE_PASSWORD,
                (const char *)profile->password);
            if (!m_tmp)
                goto Error;
            m = m_tmp;
        }

        if (profile_bm & QMI_PROFILE_AUTH_PREF)
        {
            DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_AUTH_PREF\n", fname));
            m_tmp = qmi_prepend_tlv_u8(m, TLV_WDS_CREATE_PROFILE_AUTHENTICATION,
                profile->auth_pref);
            if (!m_tmp)
                goto Error;
            m = m_tmp;
        }

        if (profile_bm & QMI_PROFILE_IPV4_ADDR_PREF)
        {
            DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_IPV4_ADDR_PREF\n", fname));
            m_tmp = qmi_prepend_tlv_netaddr(m,
                TLV_WDS_CREATE_PROFILE_IPV4_ADDRESS, profile->ipv4_addr_pref);
            if (!m_tmp)
                goto Error;
            m = m_tmp;
        }

        if (profile_bm & QMI_PROFILE_PCSCF_ADDR)
        {
            DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_PCSCF_ADDR\n", fname));
            m_tmp = qmi_prepend_tlv_u8(m,
                TLV_WDS_CREATE_PROFILE_PCSCF_USING_PCO,
                profile->pcscf_addr_using_pco);
            if (!m_tmp)
                goto Error;
            m = m_tmp;
        }
    }

    return qmi_wds_send(req, is_new ? QMI_WDS_CREATE_PROFILE :
        QMI_WDS_MODIFY_PROFILE_SETTINGS, m);

Error:
    DBG_E(DQMI_WDS, ("%s: not enough memory\n", fname));
    j_m_freem(m);
    return UWE_NOMEM;
}

/* QMI_WDS_CREATE_PROFILE request */
result_t qmi_wds_create_profile_req(qmi_request_t *req,
    qmi_profile_t *profile, uint16_t profile_bm, uint8_t profile_type)
{
    qmi_profile_identifier_t profile_id;

    profile_id.profile_type = profile_type;
    profile_id.profile_index = 0;
    return qmi_wds_write_profile_req(req, profile, profile_bm, &profile_id, 1);
}

/* QMI_WDS_MODIFY_PROFILE_SETTINGS request */
result_t qmi_wds_modify_profile_req(qmi_request_t *req,
    qmi_profile_t *profile, uint16_t profile_bm,
    qmi_profile_identifier_t *profile_id)
{
    return qmi_wds_write_profile_req(req, profile, profile_bm, profile_id, 0);
}

/* QMI_WDS_CREATE_PROFILE response */
static void qmi_wds_create_profile_resp(qmi_request_t *req, struct mbuf *m)
{
    uint8_t             type;
    uint8_t             type_mask = 0;
    result_t            err = UWE_PARAM;
    qmi_result_t        qmi_result = QMI_RESULT_SUCCESS;
    qmi_error_t         qmi_error = QMI_ERR_NONE;
    DECLARE_FNAME("qmi_wds_create_profile_resp");

    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_WDS_CREATE_PROFILE_IDENTIFIER:
            {
                qmi_profile_identifier_t        *profile_id;
                tlv_wds_profile_identifier_t    tlv;

                TLV_COPY(m, tlv);

                profile_id = (qmi_profile_identifier_t *)req->priv;
                profile_id->profile_type = tlv.profile_type;
                profile_id->profile_index = tlv.profile_index;
            }
            break;

        case TLV_RESPONSE_RESULT:
            {
                err = qmi_svc_response_result(m, &qmi_result, &qmi_error);
                if (err)
                    goto Exit;
            }
            break;

        default:
            err = UWE_PARAM;
            goto Exit;
        }

        type_mask |= type;
    }

    err = qmi_check_mandatory_tlvs(type_mask,
        TLV_WDS_CREATE_PROFILE_IDENTIFIER | TLV_RESPONSE_RESULT);

Exit:
    j_m_freem(m);

    DBG_IF(err)
        DBG_E(DQMI_WDS, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));

    qmi_request_done(req, err, qmi_result, qmi_error, req->priv, 0);
}

/* QMI_WDS_MODIFY_PROFILE_SETTINGS response */
static void qmi_wds_modify_profile_resp(qmi_request_t *req, struct mbuf *m)
{
    qmi_svc_nodata_resp(req, m);
}

/* QMI_WDS_DELETE_PROFILE request */
result_t qmi_wds_delete_profile_req(qmi_request_t *req,
    qmi_profile_identifier_t *profile_id)
{
    struct mbuf *m, *m_tmp;
    DECLARE_FNAME("qmi_wds_delete_profile_req");

    DBG_V(DQMI_WDS, ("%s: entered, req %p, type 0x%x, index %u\n", fname, req,
        profile_id->profile_type, profile_id->profile_index));

    m = j_m_gethdr(MT_DATA);
    if (!m)
        return UWE_NOMEM;

    /* Set data pointer to the end of buffer */
    M_ALIGN(m, 0);

    m->m_pkt_len = m->m_len = 0;

    m_tmp = qmi_prepend_tlv_profile_id(m, TLV_WDS_DELETE_PROFILE_IDENTIFIER,
        profile_id);
    if (!m_tmp)
        goto Error;
    m = m_tmp;

    return qmi_wds_send(req, QMI_WDS_DELETE_PROFILE, m);

Error:
    DBG_E(DQMI_WDS, ("%s: error preparing request\n", fname));
    j_m_freem(m);
    return UWE_NOMEM;
}

/* QMI_WDS_DELETE_PROFILE response */
static void qmi_wds_delete_profile_resp(qmi_request_t *req, struct mbuf *m)
{
    qmi_svc_nodata_resp(req, m);
}

/* QMI_WDS_GET_PROFILE_LIST request */
result_t qmi_wds_get_profile_list_req(qmi_request_t *req)
{
    return qmi_wds_nodata_req(req, QMI_WDS_GET_PROFILE_LIST);
}

/* QMI_WDS_GET_PROFILE_LIST response */
static void qmi_wds_get_profile_list_resp(qmi_request_t *req, struct mbuf *m)
{
    qmi_profile_desc_t  *desc = req->priv;
    uint8_t             desc_n = (uint8_t)req->priv_flags;
    uint8_t             type;
    uint8_t             type_mask = 0;
    int_t               i;
    result_t            err = UWE_PARAM;
    qmi_result_t        qmi_result = QMI_RESULT_SUCCESS;
    qmi_error_t         qmi_error = QMI_ERR_NONE;
    DECLARE_FNAME("qmi_wds_get_profile_list_resp");

    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_WDS_GET_PROFILE_LIST:
            {
                tlv_wds_profile_list_t tlv;

                TLV_COPY(m, tlv);

                if (desc && desc_n < tlv.num_instances)
                {
                    err = UWE_MSGSIZE;
                    goto Exit;
                }

                for (i = 0; i < tlv.num_instances; i++)
                {
                    uint8_t size;
                    qmi_wds_profile_list_instance_t inst;

                    size = sizeof(inst);
                    if (j_m_length(m) < size)
                    {
                        err = UWE_PARAM;
                        goto Exit;
                    }

                    j_m_copydata(m, 0, size, &inst);
                    if (desc)
                    {
                        desc[i].profile_id.profile_type = inst.profile_type;
                        desc[i].profile_id.profile_index = inst.profile_index;
                    }

                    j_m_adj(m, size);

                    size = inst.profile_name_length;
                    if (j_m_length(m) < size)
                    {
                        err = UWE_PARAM;
                        goto Exit;
                    }

                    if (desc)
                    {
                        j_m_copydata(m, 0, size, desc[i].profile_name);
                        desc[i].profile_name[size] = 0;
                    }
                    j_m_adj(m, size);
                }

                desc_n = tlv.num_instances;
            }
            break;

        case TLV_RESPONSE_RESULT:
            {
                err = qmi_svc_response_result(m, &qmi_result, &qmi_error);
                if (err)
                    goto Exit;
            }
            break;

        default:
            err = UWE_PARAM;
            goto Exit;
        }

        type_mask |= type;
    }

    err = qmi_check_mandatory_tlvs(type_mask,
        TLV_WDS_GET_PROFILE_LIST | TLV_RESPONSE_RESULT);

Exit:
    j_m_freem(m);

    if (err)
    {
        DBG_E(DQMI_WDS, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));
        desc_n = 0;
    }

    qmi_request_done(req, err, qmi_result, qmi_error, desc, desc_n);
}

/* QMI_WDS_GET_PROFILE_SETTINGS request */
result_t qmi_wds_get_profile_settings_req(qmi_request_t *req,
    qmi_profile_identifier_t *profile_id)
{
    struct mbuf *m, *m_tmp;
    DECLARE_FNAME("qmi_wds_get_profile_settings_req");

    DBG_V(DQMI_WDS, ("%s: entered, req %p, type 0x%x, index %u\n", fname, req,
        profile_id->profile_type, profile_id->profile_index));

    m = j_m_gethdr(MT_DATA);
    if (!m)
        return UWE_NOMEM;

    /* Set data pointer to the end of buffer */
    M_ALIGN(m, 0);

    m->m_pkt_len = m->m_len = 0;

    m_tmp = qmi_prepend_tlv_profile_id(m, TLV_WDS_GET_PROFILE_IDENTIFIER,
        profile_id);
    if (!m_tmp)
        goto Error;
    m = m_tmp;

    return qmi_wds_send(req, QMI_WDS_GET_PROFILE_SETTINGS, m);

Error:
    DBG_E(DQMI_WDS, ("%s: error\n", fname));
    j_m_freem(m);
    return UWE_NOMEM;
}

/* QMI_WDS_GET_DEFAULT_SETTINGS request */
result_t qmi_wds_get_default_settings_req(qmi_request_t *req,
    uint8_t profile_type)
{
    struct mbuf *m, *m_tmp;
    DECLARE_FNAME("qmi_wds_get_default_settings_req");

    DBG_V(DQMI_WDS, ("%s: entered, req %p\n", fname, req));

    m = j_m_gethdr(MT_DATA);
    if (!m)
        return UWE_NOMEM;

    /* Set data pointer to the end of buffer */
    M_ALIGN(m, 0);

    m->m_pkt_len = m->m_len = 0;

    m_tmp = qmi_prepend_tlv_u8(m, TLV_WDS_GET_PROFILE_TYPE, profile_type);
    if (!m_tmp)
        goto Error;
    m = m_tmp;

    return qmi_wds_send(req, QMI_WDS_GET_DEFAULT_SETTINGS, m);

Error:
    DBG_E(DQMI_WDS, ("%s: error\n", fname));
    j_m_freem(m);
    return UWE_NOMEM;
}

/* QMI_WDS_GET_PROFILE_SETTINGS response */
/* QMI_WDS_GET_DEFAULT_SETTINGS response */
static void qmi_wds_get_settings_resp(qmi_request_t *req, struct mbuf *m)
{
    qmi_profile_t *profile = req->priv;
    uint8_t             type;
    uint8_t             type_mask = 0;
    result_t            err = UWE_PARAM;
    qmi_result_t        qmi_result = QMI_RESULT_SUCCESS;
    qmi_error_t         qmi_error = QMI_ERR_NONE;
    DECLARE_FNAME("qmi_wds_get_settings_resp");

    if (!profile)
    {
        err = UWE_INVAL;
        goto Exit;
    }

    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_RESPONSE_RESULT:
            {
                err = qmi_svc_response_result(m, &qmi_result, &qmi_error);
                if (err)
                    goto Exit;
            }
            break;

        case TLV_WDS_CREATE_PROFILE_NAME:
            {
                err = qmi_trim_tlv_str(m, (char *)profile->profile_name,
                    QMI_MAX_STR_SIZE, NULL);
                if (err)
                    goto Exit;

                DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_NAME: %s\n", fname,
                    (const char *)profile->profile_name));
            }
            break;

        case TLV_WDS_CREATE_PROFILE_PDP_TYPE:
            {
                tlv_u8_t tlv;

                TLV_COPY(m, tlv);
                profile->pdp_type = tlv.val;
                DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_PDP_TYPE: 0x%02X\n", fname,
                    tlv.val));
            }
            break;

        case TLV_WDS_CREATE_PROFILE_APN:
            {
                err = qmi_trim_tlv_str(m, (char *)profile->apn_name,
                    QMI_MAX_STR_SIZE, NULL);
                if (err)
                    goto Exit;

                DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_APN_NAME: %s\n", fname,
                    (const char *)profile->apn_name));
            }
            break;

        case TLV_WDS_CREATE_PROFILE_PRIMARY_DNS_IPV4_ADDR:
            {
                tlv_net_address_t tlv;

                TLV_COPY(m, tlv);
                j_memcpy(profile->primary_dns_pref, tlv.address,
                    sizeof(tlv.address));
                DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_PRIMARY_DNS_PREF\n", fname));
            }
            break;

        case TLV_WDS_CREATE_PROFILE_SECONDARY_DNS_IPV4_ADDR:
            {
                tlv_net_address_t tlv;

                TLV_COPY(m, tlv);
                j_memcpy(profile->secondary_dns_pref, tlv.address,
                    sizeof(tlv.address));
                DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_SECONDARY_DNS_PREF\n",
                    fname));
            }
            break;

        case TLV_WDS_CREATE_PROFILE_UMTS_REQUESTED_QOS:
            {
                err = qmi_trim_tlv_umts_qos(m, &profile->umts_qos_requested);
                if (err)
                    goto Exit;

                DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_UMTS_QOS_REQ\n", fname));
            }
            break;

        case TLV_WDS_CREATE_PROFILE_UMTS_MINIMUM_QOS:
            {
                err = qmi_trim_tlv_umts_qos(m, &profile->umts_qos_minimum);
                if (err)
                    goto Exit;

                DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_UMTS_QOS_MIN\n", fname));
            }
            break;

        case TLV_WDS_CREATE_PROFILE_GPRS_REQUESTED_QOS:
            {
                err = qmi_trim_tlv_gprs_qos(m, &profile->gprs_qos_requested);
                if (err)
                    goto Exit;

                DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_GPRS_QOS_REQ\n", fname));
            }
            break;

        case TLV_WDS_CREATE_PROFILE_GPRS_MINIMUM_QOS:
            {
                err = qmi_trim_tlv_gprs_qos(m, &profile->gprs_qos_minimum);
                if (err)
                    goto Exit;

                DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_GPRS_QOS_MIN\n", fname));
            }
            break;

        case TLV_WDS_CREATE_PROFILE_USERNAME:
            {
                err = qmi_trim_tlv_str(m, (char *)profile->username,
                    QMI_MAX_STR_SIZE, NULL);
                if (err)
                    goto Exit;

                DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_USERNAME: %s\n", fname,
                    (const char *)profile->username));
            }
            break;

        case TLV_WDS_CREATE_PROFILE_AUTHENTICATION:
            {
                tlv_u8_t tlv;

                TLV_COPY(m, tlv);
                profile->auth_pref = tlv.val;
                DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_AUTH_PREF\n", fname));
            }
            break;

        case TLV_WDS_CREATE_PROFILE_IPV4_ADDRESS:
            {
                tlv_net_address_t tlv;

                TLV_COPY(m, tlv);
                j_memcpy(profile->ipv4_addr_pref, tlv.address,
                    sizeof(tlv.address));
                DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_IPV4_ADDR_PREF\n", fname));
            }
            break;

        case TLV_WDS_CREATE_PROFILE_PCSCF_USING_PCO:
            {
                tlv_u8_t tlv;

                TLV_COPY(m, tlv);
                profile->pcscf_addr_using_pco = tlv.val;
                DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_PCSCF_ADDR\n", fname));
            }
            break;

        default:
            err = UWE_PARAM;
            goto Exit;
        }

        type_mask |= type;
    }

    err = qmi_check_mandatory_tlvs(type_mask, TLV_RESPONSE_RESULT);

Exit:
    j_m_freem(m);

    DBG_IF(err)
        DBG_E(DQMI_WDS, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));

    qmi_request_done(req, err, qmi_result, qmi_error, profile, 0);
}

/* QMI_WDS_GET_RUNTIME_SETTINGS request */
result_t qmi_wds_get_runtime_settings_req(qmi_request_t *req,
    uint32_t settings_bm)
{
    struct mbuf *m, *m_tmp;
    DECLARE_FNAME("qmi_wds_get_runtime_settings_req");

    DBG_V(DQMI_WDS, ("%s: entered, req %p, bm 0x%lx\n", fname, req,
        settings_bm));

    /* TODO: implement all settings */
    settings_bm &= ~(QMI_RUNTIME_PCSCF_IPV4_ADDR_LIST |
        QMI_RUNTIME_PCSCF_DOMAIN_NAME_LIST);

    if ((settings_bm & QMI_RUNTIME_ALL) == QMI_RUNTIME_ALL)
        return qmi_wds_nodata_req(req, QMI_WDS_GET_RUNTIME_SETTINGS);

    m = j_m_gethdr(MT_DATA);
    if (!m)
        return UWE_NOMEM;

    /* Set data pointer to the end of buffer */
    M_ALIGN(m, 0);

    m->m_pkt_len = m->m_len = 0;

    m_tmp = qmi_prepend_tlv_u32(m, TLV_WDS_GET_RUNTIME_SETTINGS_REQUESTED,
        settings_bm);
    if (!m_tmp)
        goto Error;
    m = m_tmp;

    return qmi_wds_send(req, QMI_WDS_GET_RUNTIME_SETTINGS, m);

Error:
    DBG_E(DQMI_WDS, ("%s: error\n", fname));
    j_m_freem(m);
    return UWE_NOMEM;
}

/* QMI_WDS_GET_RUNTIME_SETTINGS response */
static void qmi_wds_get_runtime_settings_resp(qmi_request_t *req,
    struct mbuf *m)
{
    qmi_runtime_settings_t  *settings = (qmi_runtime_settings_t *)req->priv;
    uint8_t                 type;
    uint8_t                 type_mask = 0;
    result_t                err;
    qmi_result_t            qmi_result = QMI_RESULT_SUCCESS;
    qmi_error_t             qmi_error = QMI_ERR_NONE;
    DECLARE_FNAME("qmi_wds_get_runtime_settings_resp");

    if (!settings)
    {
        err = UWE_INVAL;
        goto Exit;
    }

    settings->valid_bm = 0;

    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_RESPONSE_RESULT:
            {
                err = qmi_svc_response_result(m, &qmi_result, &qmi_error);
                if (err)
                    goto Exit;
            }
            break;

        case TLV_WDS_CREATE_PROFILE_NAME:
            {
                err = qmi_trim_tlv_str(m, (char *)settings->profile_name,
                    QMI_MAX_STR_SIZE, NULL);
                if (err)
                    goto Exit;

                settings->valid_bm |= QMI_RUNTIME_PROFILE_NAME;
                DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_NAME: %s\n", fname,
                    (const char *)settings->profile_name));
            }
            break;

        case TLV_WDS_CREATE_PROFILE_PDP_TYPE:
            {
                tlv_u8_t tlv;

                TLV_COPY(m, tlv);
                settings->pdp_type = tlv.val;
                settings->valid_bm |= QMI_RUNTIME_PDP_TYPE;
                DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_PDP_TYPE: 0x%02X\n", fname,
                    tlv.val));
            }
            break;

        case TLV_WDS_CREATE_PROFILE_APN:
            {
                err = qmi_trim_tlv_str(m, (char *)settings->apn_name,
                    QMI_MAX_STR_SIZE, NULL);
                if (err)
                    goto Exit;

                settings->valid_bm |= QMI_RUNTIME_APN_NAME;
                DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_APN_NAME: %s\n", fname,
                    (const char *)settings->apn_name));
            }
            break;

        case TLV_WDS_CREATE_PROFILE_PRIMARY_DNS_IPV4_ADDR:
            {
                tlv_net_address_t tlv;

                TLV_COPY(m, tlv);
                j_memcpy(settings->primary_dns_addr, tlv.address,
                    sizeof(tlv.address));
                settings->valid_bm |= QMI_RUNTIME_DNS_ADDR;
                DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_PRIMARY_DNS_ADDR\n", fname));
            }
            break;

        case TLV_WDS_CREATE_PROFILE_SECONDARY_DNS_IPV4_ADDR:
            {
                tlv_net_address_t tlv;

                TLV_COPY(m, tlv);
                j_memcpy(settings->secondary_dns_addr, tlv.address,
                    sizeof(tlv.address));
                settings->valid_bm |= QMI_RUNTIME_DNS_ADDR;
                DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_SECONDARY_DNS_ADDR\n",
                    fname));
            }
            break;

        case TLV_WDS_CREATE_PROFILE_UMTS_REQUESTED_QOS:
            {
                err = qmi_trim_tlv_umts_qos(m, &settings->umts_qos_granted);
                if (err)
                    goto Exit;

                settings->valid_bm |= QMI_RUNTIME_GRANTED_QOS;
                DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_UMTS_QOS_REQ\n", fname));
            }
            break;

        case TLV_WDS_CREATE_PROFILE_GPRS_REQUESTED_QOS:
            {
                err = qmi_trim_tlv_gprs_qos(m, &settings->gprs_qos_granted);
                if (err)
                    goto Exit;

                settings->valid_bm |= QMI_RUNTIME_GRANTED_QOS;
                DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_GPRS_QOS_REQ\n", fname));
            }
            break;

        case TLV_WDS_CREATE_PROFILE_USERNAME:
            {
                err = qmi_trim_tlv_str(m, (char *)settings->username,
                    QMI_MAX_STR_SIZE, NULL);
                if (err)
                    goto Exit;

                settings->valid_bm |= QMI_RUNTIME_USERNAME;
                DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_USERNAME: %s\n", fname,
                    (const char *)settings->username));
            }
            break;

        case TLV_WDS_CREATE_PROFILE_AUTHENTICATION:
            {
                tlv_u8_t tlv;

                TLV_COPY(m, tlv);
                settings->auth_protocol = tlv.val;
                settings->valid_bm |= QMI_RUNTIME_AUTH_PROTOCOL;
                DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_AUTH_PROTOCOL\n", fname));
            }
            break;

        case TLV_WDS_CREATE_PROFILE_IPV4_ADDRESS:
            {
                tlv_net_address_t tlv;

                TLV_COPY(m, tlv);
                j_memcpy(settings->ipv4_addr, tlv.address,
                    sizeof(tlv.address));
                settings->valid_bm |= QMI_RUNTIME_IPV4_ADDR;
                DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_IPV4_ADDR\n", fname));
            }
            break;

        case TLV_WDS_GET_RUNTIME_PROFILE_IDENTIFIER:
            {
                tlv_wds_profile_identifier_t tlv;

                TLV_COPY(m, tlv);

                settings->profile_id.profile_type = tlv.profile_type;
                settings->profile_id.profile_index = tlv.profile_index;
                settings->valid_bm |= QMI_RUNTIME_PROFILE_ID;
                DBG_V(DQMI_WDS, ("%s: QMI_PROFILE_IDENTIFIER\n", fname));
            }
            break;

        case TLV_WDS_GET_RUNTIME_IPV4_GATEWAY:
            {
                tlv_net_address_t tlv;

                TLV_COPY(m, tlv);
                j_memcpy(settings->ipv4_gateway_addr, tlv.address,
                    sizeof(tlv.address));
                settings->valid_bm |= QMI_RUNTIME_GATEWAY_INFO;
                DBG_V(DQMI_WDS, ("%s: QMI_RUNTIME_IPV4_GATEWAY\n", fname));
            }
            break;

        case TLV_WDS_GET_RUNTIME_IPV4_SUBNET:
            {
                tlv_net_address_t tlv;

                TLV_COPY(m, tlv);
                j_memcpy(settings->ipv4_subnet, tlv.address,
                    sizeof(tlv.address));
                settings->valid_bm |= QMI_RUNTIME_GATEWAY_INFO;
                DBG_V(DQMI_WDS, ("%s: QMI_RUNTIME_IPV4_SUBNET\n", fname));
            }
            break;

        case TLV_WDS_GET_RUNTIME_PCSCF_USING_PCO:
            {
                tlv_u8_t tlv;

                TLV_COPY(m, tlv);
                settings->pcscf_addr_using_pco = tlv.val;
                settings->valid_bm |= QMI_RUNTIME_PCSCF_USING_PCO;
                DBG_V(DQMI_WDS, ("%s: QMI_RUNTIME_PCSCF_USING_PCO\n", fname));
            }
            break;

#if 0 /* TODO: implement runtime arrays */
        case TLV_WDS_GET_RUNTIME_PCSCF_IPV4_ADDR:
            {
                tlv_u8_t tlv;
                uint8_t i;

                TLV_COPY(m, tlv);
                for (i = 0; i < tlv.val; i++)
                {
                    CHECK_MLEN(m, 4);
                    if (i <= settings->num_pcscf_ipv4_addrs)
                        j_m_copydata(m, 0, 4, settings->pcscf_ipv4_addr[i]);
                    j_m_adj(m, 4);
                }

                settings->num_pcscf_ipv4_addrs = tlv.val;
                settings->valid_bm |= QMI_RUNTIME_PCSCF_IPV4_ADDR_LIST;
                DBG_V(DQMI_WDS, ("%s: QMI_RUNTIME_PCSCF_IPV4_ADDR: %u\n", fname,
                    tlv.val));
            }
            break;

        case TLV_WDS_GET_RUNTIME_PCSCF_FQDN_LIST:
            {
                tlv_u8_t tlv;
                uint8_t i;
                uw_u16_t tlv_str_len;
                uint16_t length;

                TLV_COPY(m, tlv);
                for (i = 0; i < tlv.val; i++)
                {
                    CHECK_MLEN(m, 2);
                    j_m_copydata(m, 0, 2, tlv_str_len);
                    length = ua_get_le16(tlv_str_len);
                    j_m_adj(m, 2);

                    if (length > QMI_MAX_STR_SIZE)
                    {
                        err = UWE_MSGSIZE;
                        goto Exit;
                    }

                    CHECK_MLEN(m, length);
                    if (i <= settings->num_pcscf_domain_names)
                    {
                        j_m_copydata(m, 0, length,
                            settings->pcscf_domain_name[i]);
                    }
                    j_m_adj(m, length);
                }

                settings->num_pcscf_domain_names = tlv.val;
                settings->valid_bm |= QMI_RUNTIME_PCSCF_DOMAIN_NAME_LIST;
                DBG_V(DQMI_WDS, ("%s: QMI_RUNTIME_PCSCF_FQDN_LIST: %u\n", 
                    fname, tlv.val));
            }
            break;
#endif

        default:
            err = UWE_PARAM;
            goto Exit;
        }

        type_mask |= type;
    }

    err = qmi_check_mandatory_tlvs(type_mask, TLV_RESPONSE_RESULT);

Exit:
    j_m_freem(m);

    DBG_IF(err)
        DBG_E(DQMI_WDS, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));

    qmi_request_done(req, err, qmi_result, qmi_error, settings, 0);
}

/* QMI_WDS_GET_CALL_DURATION request */
result_t qmi_wds_get_call_duration_req(qmi_request_t *req)
{
    return qmi_wds_nodata_req(req, QMI_WDS_GET_CALL_DURATION);
}

/* QMI_WDS_GET_CALL_DURATION response */
static void qmi_wds_get_call_duration_resp(qmi_request_t *req,
    struct mbuf *m)
{
    uint32_t            *msec = (uint32_t *)req->priv;
    bool_t              is_connected = 0;
    uint8_t             type;
    uint8_t             type_mask = 0;
    result_t            err;
    qmi_result_t        qmi_result = QMI_RESULT_SUCCESS;
    qmi_error_t         qmi_error = QMI_ERR_NONE;
    DECLARE_FNAME("qmi_wds_get_call_duration_resp");

    if (!msec)
    {
        err = UWE_INVAL;
        goto Exit;
    }

    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_WDS_GET_CALL_DURATION_CURRENT:
            {
                /* The TLV type tells us if we're connected or not - the
                 * duration value is the same for both TLVs */
                is_connected = 1;
            }

            /* Fallthrough */

        case TLV_WDS_GET_CALL_DURATION_LAST:
            {
                tlv_wds_call_duration_t tlv;

                TLV_COPY(m, tlv);

                msec[0] = ua_get_le32(tlv.msec_lower);
                msec[1] = ua_get_le32(tlv.msec_upper);

                DBG_V(DQMI_WDS, ("%s: duration %lu %lu\n", fname, msec[1],
                    msec[0]));
            }
            break;

        case TLV_RESPONSE_RESULT:
            {
                err = qmi_svc_response_result(m, &qmi_result, &qmi_error);
                if (err && qmi_error != QMI_ERR_OUT_OF_CALL)
                    goto Exit;
            }
            break;

        default:
            err = UWE_PARAM;
            goto Exit;
        }

        type_mask |= type;
    }

    /* At least one call duration TLV must be present */
    if ((type_mask & TLV_RESPONSE_RESULT) &&
        ((type_mask & TLV_WDS_GET_CALL_DURATION_CURRENT) ||
        (type_mask & TLV_WDS_GET_CALL_DURATION_LAST)))
    {
        err = UWE_OK;
    }
    else
    {
        err = UWE_PARAM;
    }

Exit:
    j_m_freem(m);

    DBG_IF(err)
        DBG_E(DQMI_WDS, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));

    qmi_request_done(req, err, qmi_result, qmi_error, msec, is_connected);
}

/* QMI_WDS_GET_CURRENT_DATA_BEARER_TECHNOLOGY request */
result_t qmi_wds_get_current_data_bearer_req(qmi_request_t *req)
{
    return qmi_wds_nodata_req(req, QMI_WDS_GET_CURRENT_DATA_BEARER_TECHNOLOGY);
}

/* QMI_WDS_GET_CURRENT_DATA_BEARER_TECHNOLOGY response */
static void qmi_wds_get_current_data_bearer_resp(qmi_request_t *req,
    struct mbuf *m)
{
    qmi_data_bearer_tech_t  *bearer = (qmi_data_bearer_tech_t *)req->priv;
    uint8_t                 type;
    uint8_t                 type_mask = 0;
    result_t                err = UWE_PARAM;
    qmi_result_t            qmi_result = QMI_RESULT_SUCCESS;
    qmi_error_t             qmi_error = QMI_ERR_NONE;
    DECLARE_FNAME("qmi_wds_get_current_data_bearer_resp");

    if (!bearer)
    {
        err = UWE_INVAL;
        goto Exit;
    }

    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_WDS_GET_CURRENT_DATA_BEARER_TECHNOLOGY:
            {
                tlv_wds_data_bearer_t tlv;

                TLV_COPY(m, tlv);
                bearer->current_nw = tlv.current_nw;
                bearer->rat_mask = ua_get_le32(tlv.rat_mask);
                bearer->so_mask = ua_get_le32(tlv.so_mask);
                DBG_V(DQMI_WDS, ("%s: Data bearer: 0x%x, 0x%lx, 0x%lx\n", fname,
                    bearer->current_nw, bearer->rat_mask, bearer->so_mask));
            }
            break;

        case TLV_RESPONSE_RESULT:
            {
                err = qmi_svc_response_result(m, &qmi_result, &qmi_error);
                if (err)
                    goto Exit;
            }
            break;

        default:
            err = UWE_PARAM;
            goto Exit;
        }

        type_mask |= type;
    }

    err = qmi_check_mandatory_tlvs(type_mask,
        TLV_WDS_GET_CURRENT_DATA_BEARER_TECHNOLOGY | TLV_RESPONSE_RESULT);

Exit:
    j_m_freem(m);

    DBG_IF(err)
        DBG_E(DQMI_WDS, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));

    qmi_request_done(req, err, qmi_result, qmi_error, bearer, 0);
}

void qmi_wds_input(qmi_link_t *ql, qmi_client_id_t client_id, uint16_t tid,
    qmi_request_t *req, struct mbuf *m)
{
    uint16_t            msg_id;
    result_t            err;
    DECLARE_FNAME("qmi_wds_input");

    UNUSED_VAR(tid);

    if (client_id == QMI_CTL_CLIENT_ID)
    {
        DBG_E(DQMI_WDS, ("%s: bad client id\n", fname));
        goto Error;
    }

    err = qmi_trim_msg_header(m, &msg_id);
    if (err)
    {
        DBG_E(DQMI_WDS, ("%s: bad message header\n", fname));
        goto Error;
    }

    DBG_V(DQMI_WDS, ("%s: %s, client_id %d, tid %d, msg_id 0x%x, length %lu\n",
        fname, req ? "response" : "indication", client_id, tid, msg_id,
        j_m_length(m)));

    switch (msg_id)
    {
    case QMI_WDS_RESET:
        goto Error_unsupported;

    case QMI_WDS_SET_EVENT_REPORT: /* also QMI_WDS_EVENT_REPORT_IND */
        if (req)
            qmi_wds_set_event_report_resp(req, m);
        else
            qmi_wds_event_report_ind(ql, client_id, m);
        break;

    case QMI_WDS_ABORT:
        qmi_wds_abort_resp(req, m);
        break;

    case QMI_WDS_START_NETWORK_INTERFACE:
        qmi_wds_start_network_resp(req, m);
        break;

    case QMI_WDS_STOP_NETWORK_INTERFACE:
        qmi_wds_stop_network_resp(req, m);
        break;

    case QMI_WDS_GET_PKT_SRVC_STATUS: /* also QMI_WDS_GET_PKT_SRVC_STATUS_IND */
        if (req)
            qmi_wds_get_pkt_srvc_status_resp(req, m);
        else
            qmi_wds_pkt_srvc_status_ind(ql, client_id, m);
        break;

    case QMI_WDS_GET_CURRENT_CHANNEL_RATE:
        qmi_wds_get_current_channel_rate_resp(req, m);
        break;

    case QMI_WDS_GET_PKT_STATISTICS:
        qmi_wds_get_pkt_stats_resp(req, m);
        break;

    case QMI_WDS_GO_DORMANT:
        qmi_wds_go_dormant_resp(req, m);
        break;

    case QMI_WDS_CREATE_PROFILE:
        qmi_wds_create_profile_resp(req, m);
        break;

    case QMI_WDS_MODIFY_PROFILE_SETTINGS:
        qmi_wds_modify_profile_resp(req, m);
        break;

    case QMI_WDS_DELETE_PROFILE:
        qmi_wds_delete_profile_resp(req, m);
        break;

    case QMI_WDS_GET_PROFILE_LIST:
        qmi_wds_get_profile_list_resp(req, m);
        break;

    case QMI_WDS_GET_PROFILE_SETTINGS:
    case QMI_WDS_GET_DEFAULT_SETTINGS:
        qmi_wds_get_settings_resp(req, m);
        break;

    case QMI_WDS_GET_RUNTIME_SETTINGS:
        qmi_wds_get_runtime_settings_resp(req, m);
        break;

    case QMI_WDS_SET_MIP_MODE:
    case QMI_WDS_GET_MIP_MODE:
    case QMI_WDS_GET_DORMANCY_STATUS:
        goto Error_unsupported;

    case QMI_WDS_GET_CALL_DURATION:
        qmi_wds_get_call_duration_resp(req, m);
        break;

    case QMI_WDS_GET_CURRENT_DATA_BEARER_TECHNOLOGY:
        qmi_wds_get_current_data_bearer_resp(req, m);
        break;

    default:
        DBG_E(DQMI_WDS, ("%s: bad msg_id 0x%x\n", fname, msg_id));
        goto Error;
    }

    /* Success */
    return;

Error_unsupported: /* TODO: this label should eventually go away */
    DBG_E(DQMI_WDS, ("%s: unsupported msg_id 0x%x, %s\n", fname, msg_id,
        req ? "response" : "indication"));

Error:
    j_m_freem(m);
}
