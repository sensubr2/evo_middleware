/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */

#include <qmi_internal.h>

#ifdef CONFIG_QMI_NAS

#define qmi_nas_nodata_req(req, msg_id) qmi_svc_nodata_req(req, QMI_NAS, msg_id)
#define qmi_nas_send(req, msg_id, m) qmi_request_send(req, QMI_NAS, msg_id, m)

result_t qmi_nas_init(void)
{
    DECLARE_FNAME("qmi_nas_init");

    DBG_V(DQMI_NAS, ("%s: entered\n", fname));

    return UWE_OK;
}

void qmi_nas_uninit(void)
{
    DECLARE_FNAME("qmi_nas_uninit");

    DBG_V(DQMI_NAS, ("%s: entered\n", fname));
}

result_t qmi_nas_set_event_report(qmi_request_t *req)
{
    struct mbuf                 *m, *m_tmp;
    qmi_set_event_params_t      *ep = (qmi_set_event_params_t *)req->priv;
    tlv_signal_strength_ind_t   tlv;
    uint16_t                    val_length;

    m = j_m_gethdr(MT_DATA);
    if (!m)
        return UWE_NOMEM;

    /* Set data pointer to the end of the buffer */
    M_ALIGN(m, 0);

    /* The initial length is zero. */
    m->m_pkt_len = m->m_len = 0;

    tlv.type = TLV_NAS_SIGNAL_STRENGTH_INDICATOR;
    if (ep->event_bm & QMI_EV_RSSI)
    {
        tlv.report_signal_strength = 1;

        tlv.rssi_thresholds_n =
            MIN(ep->rssi_thresholds_n, QMI_RSSI_THRESHOLD_MAX);

        j_memcpy(tlv.rssi_thresholds, ep->rssi_thresholds,
            tlv.rssi_thresholds_n);
    }
    else
    {
        tlv.report_signal_strength = 0;
        tlv.rssi_thresholds_n = 0;
    }

    val_length = 2 + tlv.rssi_thresholds_n;
    ua_set_le16(tlv.length, val_length);

    m_tmp = j_m_prepend(m, sizeof(tlv_t) + val_length);
    if (!m_tmp)
        goto Error;

    m = m_tmp;

    j_m_copyback(m, 0, sizeof(tlv_t) + val_length, &tlv);

    return qmi_nas_send(req, QMI_NAS_SET_EVENT_REPORT, m);

Error:
    j_m_freem(m);
    return UWE_NOMEM;
}

static void qmi_nas_set_event_report_resp(qmi_request_t *req,
    struct mbuf *m)
{
    qmi_svc_nodata_resp(req, m);
}

static void qmi_nas_event_report_ind(qmi_link_t *ql, qmi_client_id_t client_id,
    struct mbuf *m)
{
    qmi_event_t         ev_rssi;
    uint8_t             type;
    uint8_t             type_mask = 0;
    result_t            err = UWE_PARAM;
    DECLARE_FNAME("qmi_nas_event_report_ind");

    j_memset(&ev_rssi, 0, sizeof(qmi_event_t));
    ev_rssi.type = QMI_EV_RSSI;

    DBG_V(DQMI_NAS, ("%s: client_id %d, len %lu\n", fname, client_id,
        j_m_length(m)));

    /* Parse the message */
    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_NAS_EVENT_IND_SIGNAL_STRENGTH:
            {
                tlv_signal_strength_t tlv;
                qmi_rssi_report_t *rssi_report = &ev_rssi.u.rssi_report;

                TLV_COPY(m, tlv);

                rssi_report->dbm = tlv.dbm;
                rssi_report->radio_if = tlv.radio_if;

                DBG_V(DQMI_NAS, ("%s: RSSI %d,%d\n", fname, (int_t)tlv.dbm,
                    tlv.radio_if));
            }
            break;

        default:
            err = UWE_PARAM;
            break;
        }

        if (err)
            goto Exit;

        type_mask |= type;
    }

    if (type_mask)
        err = UWE_OK;

Exit:
    j_m_freem(m);

    if (err)
    {
        DBG_E(DQMI_NAS, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));
        return;
    }

    /* Dispatch the event data to the relevant waiter */
    qmi_svc_event_notify(ql, QMI_NAS, client_id, &ev_rssi);
}

result_t qmi_nas_abort(qmi_request_t *req)
{
    struct mbuf         *m, *m_tmp;
    qmi_request_t       *req_to_abort = (qmi_request_t *)req->priv;
    DECLARE_FNAME("qmi_nas_abort");

    DBG_V(DQMI_NAS, ("%s: entered, req %p\n", fname, req));

    m = j_m_gethdr(MT_DATA);
    if (!m)
        return UWE_NOMEM;

    /* Set data pointer to the end of buffer */
    M_ALIGN(m, 0);

    m->m_pkt_len = m->m_len = 0;

    m_tmp = qmi_prepend_tlv_u16(m, TLV_NAS_ABORT_TX_ID, req_to_abort->tid);
    if (!m_tmp)
        goto Error;
    m = m_tmp;

    return qmi_nas_send(req, QMI_NAS_ABORT, m);

Error:
    j_m_freem(m);
    return UWE_NOMEM;
}

static void qmi_nas_abort_resp(qmi_request_t *req, struct mbuf *m)
{
    qmi_svc_nodata_resp(req, m);
}

result_t qmi_nas_get_home_network(qmi_request_t *req)
{
    return qmi_nas_nodata_req(req, QMI_NAS_GET_HOME_NETWORK);
}

result_t tlv_mobile_network_copy(struct mbuf *m, qmi_mobile_network_t *dest)
{
    tlv_mobile_network_t        tlv;
    uint8_t                     length;
    result_t                    err;

    TLV_COPY(m, tlv);

    dest->mobile_country_code =
        ua_get_le16(tlv.mobile_country_code);
    dest->mobile_network_code =
        ua_get_le16(tlv.mobile_network_code);

    length = tlv.network_desc_length;
    if (length)
    {
        if (j_m_length(m) < length)
        {
            err = UWE_PARAM;
            goto Exit;
        }

        length = MIN(length, QMI_NETWORK_DESC_LEN - 1);

        /* Copy as much as we can */
        j_m_copydata(m, 0, length, dest->network_desc);

        /* Consume the entire TLV */
        j_m_adj(m, tlv.network_desc_length);
    }

    /* Terminating NULL */
    dest->network_desc[length] = '\0';

    return UWE_OK;

Exit:
    return err;
}

static void qmi_nas_get_home_network_resp(qmi_request_t *req,
    struct mbuf *m)
{
    qmi_mobile_network_t        *home_network;
    uint8_t                     type;
    uint8_t                     type_mask = 0;
    result_t                    err = UWE_PARAM;
    qmi_result_t                qmi_result = QMI_RESULT_SUCCESS;
    qmi_error_t                 qmi_error = QMI_ERR_NONE;
    DECLARE_FNAME("qmi_nas_get_home_network_resp");

    DBG_V(DQMI_NAS, ("%s: entered, req %p\n", fname, req));

    home_network = (qmi_mobile_network_t *)req->priv;

    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_NAS_HOME_NETWORK:
            err = tlv_mobile_network_copy(m, home_network);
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
        TLV_RESPONSE_RESULT | TLV_NAS_HOME_NETWORK);

Exit:
    j_m_freem(m);

    if (err)
        DBG_E(DQMI_NAS, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));
    else
        DBG_V(DQMI_NAS, ("%s: done\n", fname));

    qmi_request_done(req, err, qmi_result, qmi_error, req->priv, 0);
}

result_t qmi_nas_get_serving_system(qmi_request_t *req)
{
    return qmi_nas_nodata_req(req, QMI_NAS_GET_SERVING_SYSTEM);
}

static void qmi_nas_get_serving_system_resp(qmi_request_t *req,
    struct mbuf *m)
{
    qmi_serving_system_t        *serving_system;
    uint8_t                     type;
    uint8_t                     type_mask = 0;
    result_t                    err = UWE_PARAM;
    qmi_result_t                qmi_result = QMI_RESULT_SUCCESS;
    qmi_error_t                 qmi_error = QMI_ERR_NONE;
    DECLARE_FNAME("qmi_nas_get_serving_system_resp");

    DBG_V(DQMI_NAS, ("%s: entered, req %p\n", fname, req));

    serving_system = (qmi_serving_system_t *)req->priv;

    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_NAS_SERVING_SYSTEM:
            {
                tlv_serving_system_t tlv;

                TLV_COPY(m, tlv);

                serving_system->registration_state = tlv.registration_state;
                serving_system->cs_attach_state = tlv.cs_attach_state;
                serving_system->ps_attach_state = tlv.ps_attach_state;
                serving_system->registered_network = tlv.registered_network;
                serving_system->radio_if_n = tlv.radio_if_n;

                if (!tlv.radio_if_n)
                    break;

                if (j_m_length(m) < tlv.radio_if_n)
                {
                    err = UWE_PARAM;
                    goto Exit;
                }

                if (sizeof(serving_system->radio_if) < tlv.radio_if_n)
                {
                    err = UWE_MSGSIZE;
                    goto Exit;
                }

                j_m_copydata(m, 0, tlv.radio_if_n, serving_system->radio_if);
                j_m_adj(m, tlv.radio_if_n);
                break;
            }

        case TLV_NAS_ROAMING_INDICATOR:
            {
                tlv_roaming_indicator_t tlv;

                TLV_COPY(m, tlv);

                serving_system->roaming = tlv.val;
                break;
            }

        case TLV_NAS_DATA_SERVICE_CAPABILITY:
            {
                tlv_data_capability_list_t tlv;

                TLV_COPY(m, tlv);

                serving_system->data_caps_n = tlv.val;

                if (!tlv.val)
                    break;

                if (j_m_length(m) < tlv.val)
                {
                    err = UWE_PARAM;
                    goto Exit;
                }

                if (sizeof(serving_system->data_caps) < tlv.val)
                {
                    err = UWE_MSGSIZE;
                    goto Exit;
                }

                j_m_copydata(m, 0, tlv.val, serving_system->data_caps);
                j_m_adj(m, tlv.val);
                break;
            }

        case TLV_NAS_CURRENT_PLMN:
            err = tlv_mobile_network_copy(m, &serving_system->current_plmn);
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
        TLV_RESPONSE_RESULT | TLV_NAS_SERVING_SYSTEM);

Exit:
    j_m_freem(m);

    if (err)
        DBG_E(DQMI_NAS, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));
    else
        DBG_V(DQMI_NAS, ("%s: done\n", fname));

    qmi_request_done(req, err, qmi_result, qmi_error, req->priv, 0);
}

static void qmi_nas_get_serving_system_ind(qmi_link_t *ql,
    qmi_client_id_t client_id, struct mbuf *m)
{
    qmi_event_t                 ev_serving_system;
    qmi_serving_system_t        *serving_system;
    uint8_t                     type;
    uint8_t                     type_mask = 0;
    result_t                    err = UWE_PARAM;
    DECLARE_FNAME("qmi_nas_get_serving_system_ind");

    j_memset(&ev_serving_system, 0, sizeof(qmi_event_t));
    serving_system = &ev_serving_system.u.serving_system;

    DBG_V(DQMI_NAS, ("%s: client_id %d, len %lu\n", fname, client_id,
        j_m_length(m)));

    /* Parse the message */
    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        /* statistics */
        case TLV_NAS_SERVING_SYSTEM:
            {
                tlv_serving_system_t tlv;

                TLV_COPY(m, tlv);

                serving_system->registration_state = tlv.registration_state;
                serving_system->cs_attach_state = tlv.cs_attach_state;
                serving_system->ps_attach_state = tlv.ps_attach_state;
                serving_system->registered_network = tlv.registered_network;
                serving_system->radio_if_n = tlv.radio_if_n;

                if (!tlv.radio_if_n)
                    break;

                if (j_m_length(m) < tlv.radio_if_n)
                {
                    err = UWE_PARAM;
                    goto Exit;
                }

                if (sizeof(serving_system->radio_if) < tlv.radio_if_n)
                {
                    err = UWE_MSGSIZE;
                    goto Exit;
                }

                j_m_copydata(m, 0, tlv.radio_if_n, serving_system->radio_if);
                j_m_adj(m, tlv.radio_if_n);
            }
            break;

        case TLV_NAS_ROAMING_INDICATOR:
            {
                tlv_roaming_indicator_t tlv;

                TLV_COPY(m, tlv);

                serving_system->roaming = tlv.val;
                break;
            }

        case TLV_NAS_DATA_SERVICE_CAPABILITY:
            {
                tlv_data_capability_list_t tlv;

                TLV_COPY(m, tlv);

                serving_system->data_caps_n = tlv.val;

                if (!tlv.val)
                    break;

                if (j_m_length(m) < tlv.val)
                {
                    err = UWE_PARAM;
                    goto Exit;
                }

                if (sizeof(serving_system->data_caps) < tlv.val)
                {
                    err = UWE_MSGSIZE;
                    goto Exit;
                }

                j_m_copydata(m, 0, tlv.val, serving_system->data_caps);
                j_m_adj(m, tlv.val);
                break;
            }

        case TLV_NAS_CURRENT_PLMN:
            err = tlv_mobile_network_copy(m, &serving_system->current_plmn);
            break;

        default:
            err = UWE_PARAM;
            break;
        }

        if (err)
            goto Exit;

        type_mask |= type;
    }

    if (type_mask)
    {
        err = UWE_OK;
        ev_serving_system.type = QMI_EV_SERVING_SYSTEM;
    }

Exit:
    j_m_freem(m);

    if (err)
    {
        DBG_E(DQMI_NAS, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));
        return;
    }

    /* Dispatch the event data to the relevant waiter */
    qmi_svc_event_notify(ql, QMI_NAS, client_id, &ev_serving_system);
}

result_t qmi_nas_get_signal_strength(qmi_request_t *req)
{
    return qmi_nas_nodata_req(req, QMI_NAS_GET_SIGNAL_STRENGTH);
}

static void qmi_nas_get_signal_strength_resp(qmi_request_t *req,
    struct mbuf *m)
{
    qmi_rssi_t                  *qmi_rssi;
    uint8_t                     type;
    uint8_t                     type_mask = 0;
    result_t                    err = UWE_PARAM;
    qmi_result_t                qmi_result = QMI_RESULT_SUCCESS;
    qmi_error_t                 qmi_error = QMI_ERR_NONE;
    DECLARE_FNAME("qmi_nas_get_signal_strength_resp");

    DBG_V(DQMI_NAS, ("%s: entered, req %p\n", fname, req));

    qmi_rssi = (qmi_rssi_t *)req->priv;

    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_NAS_SIGNAL_STRENGTH:
            {
                tlv_signal_strength_t tlv;

                TLV_COPY(m, tlv);

                qmi_rssi->primary.dbm = (int8_t)tlv.dbm;
                qmi_rssi->primary.radio_if = tlv.radio_if;

                break;
            }

        case TLV_NAS_SIGNAL_STRENGTH_LIST:
            {
                tlv_signal_strength_list_t tlv;
                uint16_t tlv_array_size;

                TLV_COPY(m, tlv);

                /* tlv.val is the number of array elements, each element is 2
                 * bytes */
                tlv_array_size = 2 * ua_get_le16(tlv.val);

                if (!tlv_array_size)
                    break;

                if (j_m_length(m) < tlv_array_size)
                {
                    err = UWE_PARAM;
                    goto Exit;
                }

                if (sizeof(qmi_rssi->additional) < tlv_array_size)
                {
                    err = UWE_MSGSIZE;
                    goto Exit;
                }

                j_m_copydata(m, 0, tlv_array_size, qmi_rssi->additional);
                j_m_adj(m, tlv_array_size);
                break;
            }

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
        TLV_RESPONSE_RESULT | TLV_NAS_SIGNAL_STRENGTH);

Exit:
    j_m_freem(m);

    if (err)
        DBG_E(DQMI_NAS, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));
    else
        DBG_V(DQMI_NAS, ("%s: done\n", fname));

    qmi_request_done(req, err, qmi_result, qmi_error, req->priv, 0);
}

result_t qmi_nas_initiate_network_register(qmi_request_t *req)
{
    struct mbuf                 *m, *m_tmp;
    qmi_network_register_t      *net_reg = (qmi_network_register_t *)req->priv;

    m = j_m_gethdr(MT_DATA);
    if (!m)
        return UWE_NOMEM;

    /* Set data pointer to the end of buffer */
    M_ALIGN(m, 0);

    m->m_pkt_len = m->m_len = 0;

    m_tmp = qmi_prepend_tlv_u8(m, TLV_NAS_REGISTER_ACTION,
        net_reg->register_action);
    if (!m_tmp)
        goto Error;

    m = m_tmp;

    if (net_reg->register_action == QMI_NETWORK_REGISTER_MANUAL)
    {
        tlv_manual_network_register_info_t tlv;

        m_tmp = j_m_prepend(m, sizeof(tlv));
        if (!m_tmp)
            goto Error;

        m = m_tmp;

        tlv.type = TLV_NAS_MANUAL_NETWORK_REGISTER_INFO;
        ua_set_le16(tlv.length, sizeof(tlv) - sizeof(tlv_t));

        ua_set_le16(tlv.mobile_country_code,
            net_reg->manual_reg_info.mobile_country_code);

        ua_set_le16(tlv.mobile_network_code,
            net_reg->manual_reg_info.mobile_network_code);

        tlv.radio_access_tech = net_reg->manual_reg_info.radio_access_tech;

        j_m_copyback(m, 0, sizeof(tlv), &tlv);
    }

    return qmi_nas_send(req, QMI_NAS_INITIATE_NETWORK_REGISTER, m);

Error:
    j_m_freem(m);
    return UWE_NOMEM;
}

static void qmi_nas_initiate_network_register_resp(qmi_request_t *req,
    struct mbuf *m)
{
    qmi_svc_nodata_resp(req, m);
}

result_t qmi_nas_initiate_attach(qmi_request_t *req)
{
    struct mbuf                 *m, *m_tmp;
    qmi_ps_attach_action_t      attach = *(qmi_ps_attach_action_t *)req->priv;

    m = j_m_gethdr(MT_DATA);
    if (!m)
        return UWE_NOMEM;

    /* Set data pointer to the end of buffer */
    M_ALIGN(m, 0);

    m->m_pkt_len = m->m_len = 0;

    m_tmp = qmi_prepend_tlv_u8(m, TLV_NAS_PS_ATTACH_ACTION, attach);
    if (!m_tmp)
        goto Error;
    m = m_tmp;

    return qmi_nas_send(req, QMI_NAS_INITIATE_ATTACH, m);

Error:
    j_m_freem(m);
    return UWE_NOMEM;
}

static void qmi_nas_initiate_attach_resp(qmi_request_t *req, struct mbuf *m)
{
    qmi_svc_nodata_resp(req, m);
}

result_t qmi_nas_perform_network_scan(qmi_request_t *req)
{
    return qmi_nas_nodata_req(req, QMI_NAS_PERFORM_NETWORK_SCAN);
}

static void qmi_nas_perform_network_scan_resp(qmi_request_t *req,
    struct mbuf *m)
{
    qmi_net_scan_info_t *desc = (qmi_net_scan_info_t *)req->priv;
    uint16_t            desc_n = (uint16_t)req->priv_flags;
    uint8_t             type;
    uint8_t             type_mask = 0;
    int_t               i;
    result_t            err = UWE_PARAM;
    qmi_result_t        qmi_result = QMI_RESULT_SUCCESS;
    qmi_error_t         qmi_error = QMI_ERR_NONE;
    DECLARE_FNAME("qmi_nas_perform_network_scan_resp");

    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_NAS_3GPP_NETWORK_INFORMATION:
            {
                tlv_nas_network_scan_list_t tlv;

                TLV_COPY(m, tlv);

                if (desc && desc_n <
                    ua_get_le16(tlv.num_network_info_instances))
                {
                    err = UWE_MSGSIZE;
                    goto Exit;
                }

                desc_n = ua_get_le16(tlv.num_network_info_instances);

                for (i = 0; i < desc_n; i++)
                {
                    uint8_t size;
                    nas_network_scan_instance_t inst;

                    size = sizeof(inst);
                    CHECK_MLEN(m, size);

                    j_m_copydata(m, 0, size, &inst);
                    if (desc)
                    {
                        desc[i].mobile_country_code =
                            ua_get_le16(inst.mobile_country_code);
                        desc[i].mobile_network_code =
                            ua_get_le16(inst.mobile_network_code);
                    }

                    j_m_adj(m, size);

                    size = inst.network_desc_length;
                    CHECK_MLEN(m, size);

                    if (desc)
                    {
                        j_m_copydata(m, 0, size, desc[i].network_desc);
                        desc[i].network_desc[size] = '\0';
                    }

                    j_m_adj(m, size);
                }
            }
            break;

        case TLV_RESPONSE_RESULT:
            err = qmi_svc_response_result(m, &qmi_result, &qmi_error);
            break;

        default:
            err = UWE_PARAM;
        }

        if (err)
             goto Exit;

        type_mask |= type;
    }

    err = qmi_check_mandatory_tlvs(type_mask,
        TLV_NAS_3GPP_NETWORK_INFORMATION | TLV_RESPONSE_RESULT);

Exit:
    j_m_freem(m);

    if (err && qmi_error != QMI_ERR_ABORTED)
    {
        DBG_E(DQMI_WDS, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));
        desc_n = 0;
    }

    qmi_request_done(req, err, qmi_result, qmi_error, desc, desc_n);
}

void qmi_nas_input(qmi_link_t *ql, qmi_client_id_t client_id, uint16_t tid,
    qmi_request_t *req, struct mbuf *m)
{
    uint16_t            msg_id;
    result_t            err;
    DECLARE_FNAME("qmi_nas_input");

    UNUSED_VAR(ql);
    UNUSED_VAR(tid);

    if (client_id == QMI_CTL_CLIENT_ID)
    {
        DBG_E(DQMI_NAS, ("%s: bad client id\n", fname));
        goto Error;
    }

    err = qmi_trim_msg_header(m, &msg_id);
    if (err)
    {
        DBG_E(DQMI_NAS, ("%s: bad message header\n", fname));
        goto Error;
    }

    DBG_V(DQMI_NAS, ("%s: %s client_id %d, tid %d, msg_id 0x%x, length %lu\n",
        fname, req ? "response" : "indication", client_id, tid, msg_id,
        j_m_length(m)));

    switch (msg_id)
    {
    case QMI_NAS_RESET:
        goto Error_unsupported;

    case QMI_NAS_ABORT:
        qmi_nas_abort_resp(req, m);
        break;

    case QMI_NAS_SET_EVENT_REPORT:
        if (req)
            qmi_nas_set_event_report_resp(req, m);
        else
            qmi_nas_event_report_ind(ql, client_id, m);
        break;

    case QMI_NAS_GET_SIGNAL_STRENGTH:
        qmi_nas_get_signal_strength_resp(req, m);
        break;

    case QMI_NAS_PERFORM_NETWORK_SCAN:
        qmi_nas_perform_network_scan_resp(req, m);
        break;

    case QMI_NAS_INITIATE_NETWORK_REGISTER:
        qmi_nas_initiate_network_register_resp(req, m);
        break;

    case QMI_NAS_INITIATE_ATTACH:
        qmi_nas_initiate_attach_resp(req, m);
        break;

    case QMI_NAS_GET_SERVING_SYSTEM:
        if (req)
            qmi_nas_get_serving_system_resp(req, m);
        else
            qmi_nas_get_serving_system_ind(ql, client_id, m);
        break;

    case QMI_NAS_GET_HOME_NETWORK:
        qmi_nas_get_home_network_resp(req, m);
        break;

    case QMI_NAS_GET_PREFERRED_NETWORKS:
    case QMI_NAS_SET_PREFERRED_NETWORKS:
    case QMI_NAS_GET_FORBIDDEN_NETWORKS:
    case QMI_NAS_SET_FORBIDDEN_NETWORKS:
        goto Error_unsupported;

    default:
        DBG_E(DQMI_NAS, ("%s: bad msg_id 0x%x\n", fname, msg_id));
        goto Error;
    }

    /* Success */
    return;

Error_unsupported: /* TODO: this label should eventually go away */
    DBG_E(DQMI_NAS, ("%s: unsupported msg_id 0x%x, %s\n", fname, msg_id,
        req ? "response" : "indication"));

Error:
    j_m_freem(m);
}

#endif /* CONFIG_QMI_NAS */

