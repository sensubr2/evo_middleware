/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */

#include <qmi_internal.h>

#define qmi_ctl_send(req, msg_id, m) qmi_request_send(req, QMI_CTL, msg_id, m)

result_t qmi_ctl_init(void)
{
    DECLARE_FNAME("qmi_ctl_init");

    DBG_V(DQMI_CTL, ("%s: entered\n", fname));

    return UWE_OK;
}

void qmi_ctl_uninit(void)
{
    DECLARE_FNAME("qmi_ctl_uninit");

    DBG_V(DQMI_CTL, ("%s: entered\n", fname));
}

static result_t qmi_ctl_set_instance_id_req(qmi_request_t *req)
{
    struct mbuf                 *m;
    tlv_host_driver_instance_t  tlv;

    m = j_m_gethdr(MT_DATA);
    if (!m)
        return UWE_NOMEM;

    tlv.type = TLV_CTL_SET_INSTANCE_ID_HOST;
    ua_set_le16(tlv.length, sizeof(tlv.host_link_id));
    tlv.host_link_id = req->ql->qmi_link_id.host_link_id;

    /* Adjust the data pointer so that the data will be placed at the end of
     * mbuf */
    M_ALIGN(m, sizeof(tlv));

    j_m_copyback(m, 0, sizeof(tlv), &tlv);

    m->m_pkt_len = m->m_len = sizeof(tlv);

    return qmi_ctl_send(req, QMI_CTL_SET_INSTANCE_ID, m);
}

static result_t qmi_ctl_set_instance_id_resp(qmi_request_t *req,
    struct mbuf *m)
{
    uint8_t             type;
    uint8_t             type_mask = 0;
    qmi_result_t        qmi_result = QMI_RESULT_SUCCESS;
    qmi_error_t         qmi_error = QMI_ERR_NONE;
    result_t            err;
    qmi_link_t          *ql = req->ql;
    DECLARE_FNAME("qmi_ctl_set_instance_id_resp");

    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_CTL_SET_INSTANCE_ID_QMI_LINK:
            {
                tlv_qmi_link_id_t tlv;

                TLV_COPY(m, tlv);

                if (ql->qmi_link_id.host_link_id != tlv.host_link_id)
                {
                    err = UWE_PARAM;
                    goto Exit;
                }

                ql->qmi_link_id.device_link_id = tlv.device_link_id;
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
        TLV_CTL_SET_INSTANCE_ID_QMI_LINK | TLV_RESPONSE_RESULT);

Exit:
    j_m_freem(m);

    DBG_IF(err)
        DBG_E(DQMI_CTL, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));

    qmi_request_done(req, err, qmi_result, qmi_error, NULL, 0);

    return err;
}

static result_t qmi_ctl_get_version_info_req(qmi_request_t *req)
{
    return qmi_svc_nodata_req(req, QMI_CTL, QMI_CTL_GET_VERSION_INFO);
}

static result_t qmi_ctl_get_version_info_resp(qmi_request_t *req,
    struct mbuf *m)
{
    qmi_ver_list_elem_t ver;
    uint8_t             svc_type;
    uint8_t             type;
    uint8_t             type_mask = 0;
    int_t               i;
    qmi_link_t          *ql = req->ql;
    qmi_result_t        qmi_result = QMI_RESULT_SUCCESS;
    qmi_error_t         qmi_error = QMI_ERR_NONE;
    result_t            err;
    DECLARE_FNAME("qmi_ctl_get_version_info_resp");

    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_CTL_GET_VERSION_INFO_LIST:
            {
                tlv_qmi_svc_ver_list_t tlv;

                TLV_COPY(m, tlv);

                CHECK_MLEN(m, tlv.num_instances * sizeof(qmi_ver_list_elem_t));

                for (i = 0; i < tlv.num_instances; i++)
                {
                    j_m_copydata(m, 0, sizeof(ver), &ver);
                    j_m_adj(m, sizeof(ver));

                    svc_type = ver.svc_type;
                    if (svc_type >= QMI_SERVICE_LAST)
                    {
                        /* TODO: handle unknown services */
                        DBG_I(DQMI_CTL, ("%s: svc_type 0x%02x, version %u.%u\n",
                            fname, svc_type, ua_get_le16(ver.major),
                            ua_get_le16(ver.minor)));
                        continue;
                    }

                    /*
                     * 'svc_type' is used as an index into the array.
                     * This way, addendum version can be easily updated.
                     */
                    ql->ver[svc_type].major = ua_get_le16(ver.major);
                    ql->ver[svc_type].minor = ua_get_le16(ver.minor);
                }

                break;
            }
        case TLV_RESPONSE_RESULT:
            {
                err = qmi_svc_response_result(m, &qmi_result, &qmi_error);
                if (err)
                    goto Exit;
                break;
            }
        case TLV_CTL_GET_VERSION_INFO_ADDENDUM_LIST:
            {
                uint8_t num_instances;
                tlv_addendum_ver_list_t tlv;

                TLV_COPY(m, tlv);

                if (tlv.addendum_label_length)
                {
                    CHECK_MLEN(m, tlv.addendum_label_length);

                    j_m_copydata(m, 0, tlv.addendum_label_length,
                        ql->addendum_label);
                    j_m_adj(m, tlv.addendum_label_length);
                }

                ql->addendum_label_length = tlv.addendum_label_length;

                CHECK_MLEN(m, sizeof(num_instances));

                j_m_copydata(m, 0, sizeof(num_instances), &num_instances);
                j_m_adj(m, sizeof(num_instances));

                CHECK_MLEN(m, num_instances * sizeof(qmi_ver_list_elem_t));

                for (i = 0; i < num_instances; i++)
                {
                    j_m_copydata(m, 0, sizeof(ver), &ver);
                    j_m_adj(m, sizeof(ver));

                    svc_type = ver.svc_type;
                    if (svc_type >= QMI_SERVICE_LAST)
                    {
                        /* TODO: handle unknown services */
                        DBG_I(DQMI_CTL,("%s: svc_type 0x%02x, addendum %u.%u\n",
                            fname, svc_type, ua_get_le16(ver.major),
                            ua_get_le16(ver.minor)));
                        continue;
                    }

                    ql->ver[svc_type].addendum_major = ua_get_le16(ver.major);
                    ql->ver[svc_type].addendum_minor = ua_get_le16(ver.minor);
                }

                break;
            }
        default:
            err = UWE_PARAM;
            goto Exit;
        }

        type_mask |= type;
    }

    err = qmi_check_mandatory_tlvs(type_mask,
        TLV_CTL_GET_VERSION_INFO_LIST | TLV_RESPONSE_RESULT);

Exit:
    j_m_freem(m);

    DBG_IF(err)
        DBG_E(DQMI_CTL, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));

    qmi_request_done(req, err, qmi_result, qmi_error, NULL, 0);

    return err;
}

static result_t qmi_ctl_get_client_id_req(qmi_request_t *req,
    qmi_svc_type_t svc_type)
{
    struct mbuf                 *m;
    tlv_qmi_service_type_t      tlv;

    m = j_m_gethdr(MT_DATA);
    if (!m)
        return UWE_NOMEM;

    tlv.type = TLV_CTL_GET_CLIENT_ID;
    ua_set_le16(tlv.length, sizeof(tlv.svc_type));
    tlv.svc_type = svc_type;

    /* Adjust the data pointer so that the data will be placed at the end of
     * mbuf */
    M_ALIGN(m, sizeof(tlv));

    j_m_copyback(m, 0, sizeof(tlv), &tlv);

    m->m_pkt_len = m->m_len = sizeof(tlv);

    return qmi_ctl_send(req, QMI_CTL_GET_CLIENT_ID, m);
}

static result_t qmi_ctl_get_client_id_resp(qmi_request_t *req,
    struct mbuf *m)
{
    uint8_t             type;
    uint8_t             type_mask = 0;
    qmi_client_id_t     client_id = 0;
    qmi_result_t        qmi_result = QMI_RESULT_SUCCESS;
    qmi_error_t         qmi_error = QMI_ERR_NONE;
    result_t            err;
    DECLARE_FNAME("qmi_ctl_get_client_id_resp");

    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_CTL_CLIENT_ID_INFO:
            {
                tlv_assigned_client_id_t        tlv;

                TLV_COPY(m, tlv);
                client_id = tlv.client_id;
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
        TLV_CTL_CLIENT_ID_INFO | TLV_RESPONSE_RESULT);

Exit:
    j_m_freem(m);

    DBG_IF(err)
        DBG_E(DQMI_CTL, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));

    qmi_request_done(req, err, qmi_result, qmi_error, NULL, client_id);

    return err;
}

static result_t qmi_ctl_release_client_id_req(qmi_request_t *req,
    qmi_svc_type_t svc_type, qmi_client_id_t client_id)
{
    struct mbuf                 *m;
    tlv_released_client_id_t    tlv;

    m = j_m_gethdr(MT_DATA);
    if (!m)
        return UWE_NOMEM;

    tlv.type = TLV_CTL_CLIENT_ID_INFO;
    ua_set_le16(tlv.length, sizeof(tlv.svc_type) + sizeof(tlv.client_id));
    tlv.svc_type = svc_type;
    tlv.client_id = client_id;

    /* Adjust the data pointer so that the data will be placed at the end of
     * mbuf */
    M_ALIGN(m, sizeof(tlv));

    j_m_copyback(m, 0, sizeof(tlv), &tlv);

    m->m_pkt_len = m->m_len = sizeof(tlv);

    return qmi_ctl_send(req, QMI_CTL_RELEASE_CLIENT_ID, m);
}

static result_t qmi_ctl_release_client_id_resp(qmi_request_t *req,
    struct mbuf *m)
{
    uint8_t             type;
    uint8_t             type_mask = 0;
    qmi_result_t        qmi_result = QMI_RESULT_SUCCESS;
    qmi_error_t         qmi_error = QMI_ERR_NONE;
    result_t            err;
    DECLARE_FNAME("qmi_ctl_release_client_id_resp");

    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_CTL_CLIENT_ID_INFO:
            {
                tlv_released_client_id_t        tlv;

                TLV_COPY(m, tlv);

                /* We are done, because QMI CTL requests are serialized.
                 * Otherwise, we would need to match svc_type and client_id
                 * of the "response" with those of the "request" */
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
        TLV_CTL_CLIENT_ID_INFO | TLV_RESPONSE_RESULT);

Exit:
    j_m_freem(m);

    DBG_IF(err)
        DBG_E(DQMI_CTL, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));

    qmi_request_done(req, err, qmi_result, qmi_error, NULL, 0);

    return err;
}

static result_t qmi_ctl_revoke_client_id_ind(qmi_link_t *ql, struct mbuf *m)
{
    DECLARE_FNAME("qmi_ctl_revoke_client_id_ind");
    UNUSED_VAR(ql);
    UNUSED_VAR(m);

    DBG_E(DQMI_CTL, ("%s: not implemented\n", fname));

    return UWE_OK;
}

static result_t qmi_ctl_invalid_client_id_ind(qmi_link_t *ql, struct mbuf *m)
{
    DECLARE_FNAME("qmi_ctl_invalid_client_id_ind");
    UNUSED_VAR(ql);
    UNUSED_VAR(m);

    DBG_E(DQMI_CTL, ("%s: not implemented\n", fname));

    return UWE_OK;
}

static result_t qmi_ctl_set_data_format_req(qmi_request_t *req, bool_t qos,
    uint16_t qmi_data_format)
{
    struct mbuf                 *m, *m_tmp;
    tlv_data_format_qos_t       tlv_qos;
    tlv_data_format_prot_t      tlv_prot;

    m = j_m_gethdr(MT_DATA);
    if (!m)
        return UWE_NOMEM;

    /* The below is not by the spec, but according to customer suggestion
     * See more details in B82020 */

    /* Optional TLV */
    tlv_prot.type = TLV_CTL_SET_DATA_FORMAT_PROTOCOL;
    ua_set_le16(tlv_prot.length, sizeof(tlv_prot.prot));
    ua_set_le16(tlv_prot.prot, qmi_data_format); /* Set Ethernet or IP */

    /* Adjust the data pointer so that the data will be placed at the end of
     * mbuf */
    M_ALIGN(m, sizeof(tlv_prot));
    j_m_copyback(m, 0, sizeof(tlv_prot), &tlv_prot);

    /* Mandatory TLV */
    tlv_qos.type = TLV_CTL_SET_DATA_FORMAT_QOS;
    ua_set_le16(tlv_qos.length, sizeof(tlv_qos.qos));
    tlv_qos.qos = qos ? 1 : 0;

    m_tmp = j_m_prepend(m, sizeof(tlv_qos));
    if (!m_tmp)
    {
        j_m_freem(m);
        return UWE_NOMEM;
    }

    m = m_tmp;
    j_m_copyback(m, 0, sizeof(tlv_qos), &tlv_qos);

    m->m_pkt_len = m->m_len = sizeof(tlv_qos) + sizeof(tlv_prot);

    return qmi_ctl_send(req, QMI_CTL_SET_DATA_FORMAT, m);
}

static result_t qmi_ctl_set_data_format_resp(qmi_request_t *req,
    struct mbuf *m)
{
    uint8_t             type;
    uint8_t             type_mask = 0;
    qmi_result_t        qmi_result = QMI_RESULT_SUCCESS;
    qmi_error_t         qmi_error = QMI_ERR_NONE;
    result_t            err;
    DECLARE_FNAME("qmi_ctl_set_data_format_resp");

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
                break;
            }
        case TLV_CTL_SET_DATA_FORMAT_PROTOCOL:
            {
                tlv_data_format_prot_t tlv;

                /* TODO: check which QMI link protocol is reported
                 * (Ethernet or IP) */

                TLV_COPY(m, tlv);

                DBG_I(DQMI_CTL, ("%s: protocol %x\n", fname, 
                    ua_get_le16(tlv.prot)));
                break;
            }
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
        DBG_E(DQMI_CTL, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));

    qmi_request_done(req, err, qmi_result, qmi_error, NULL, 0);

    return err;
}

void qmi_ctl_input(qmi_link_t *ql, qmi_client_id_t client_id, uint16_t tid,
    qmi_request_t *req, struct mbuf *m)
{
    uint16_t            msg_id;
    result_t            err;
    DECLARE_FNAME("qmi_ctl_input");

    UNUSED_VAR(tid);

    if (client_id != QMI_CTL_CLIENT_ID)
    {
        DBG_E(DQMI_CTL, ("%s: bad client id\n", fname));
        goto Error;
    }

    err = qmi_trim_msg_header(m, &msg_id);
    if (err)
    {
        DBG_E(DQMI_CTL, ("%s: bad message header\n", fname));
        goto Error;
    }

    DBG_V(DQMI_CTL, ("%s: %s, client_id %d, tid %d, msg_id %d, length %lu\n",
        fname, req ? "response" : "indication", client_id, tid, msg_id,
        j_m_length(m)));

    switch (msg_id)
    {
    case QMI_CTL_SET_INSTANCE_ID:
        qmi_ctl_set_instance_id_resp(req, m);
        break;

    case QMI_CTL_GET_VERSION_INFO:
        qmi_ctl_get_version_info_resp(req, m);
        break;

    case QMI_CTL_GET_CLIENT_ID:
        qmi_ctl_get_client_id_resp(req, m);
        break;

    case QMI_CTL_RELEASE_CLIENT_ID:
        qmi_ctl_release_client_id_resp(req, m);
        break;

    case QMI_CTL_REVOKE_CLIENT_ID_IND:
        qmi_ctl_revoke_client_id_ind(ql, m);
        break;

    case QMI_CTL_INVALID_CLIENT_ID_IND:
        qmi_ctl_invalid_client_id_ind(ql, m);
        break;

    case QMI_CTL_SET_DATA_FORMAT:
        qmi_ctl_set_data_format_resp(req, m);
        break;

    default:
        DBG_E(DQMI_CTL, ("%s: bad msg_id %d\n", fname, msg_id));
        goto Error;
    }

    /* Success */
    return;

Error:
    j_m_freem(m);
}

/*
 * QMI CTL api
 */
result_t qmi_ctl_link_config(qmi_link_t *ql, bool_t qos,
    uint16_t qmi_data_format)
{
    qmi_request_t *req;
    result_t err;
    DECLARE_FNAME("qmi_ctl_link_config");

    DBG_V(DQMI_CTL, ("%s: entered\n", fname));

    err = qmi_request_alloc(NULL, ql, &req);
    if (err)
        return err;

    /* Link configuration sequence:
     *     QMI_CTL_SET_INSTANCE_ID
     *     QMI_CTL_GET_VERSION_INFO
     *     QMI_CTL_SET_DATA_FORMAT
     */
    DBG_X(DQMI_CTL, ("%s: QMI_CTL_SET_INSTANCE_ID\n", fname));
    err = qmi_ctl_set_instance_id_req(req);
    if (err)
        goto Exit;

    DBG_X(DQMI_CTL, ("%s: set_instance_id request wait\n", fname));
    err = qmi_request_wait(req, QMI_REQ_TIMEOUT);
    if (err || req->err)
        goto Exit;

    DBG_X(DQMI_CTL, ("%s: QMI_CTL_GET_VERSION_INFO\n", fname));
    qmi_request_reuse(req);
    err = qmi_ctl_get_version_info_req(req);
    if (err)
        goto Exit;

    DBG_X(DQMI_CTL, ("%s: get_version_info request wait\n", fname));
    err = qmi_request_wait(req, QMI_REQ_TIMEOUT);
    if (err || req->err)
        goto Exit;

    if (!qos && qmi_data_format == QMI_DATA_FORMAT_DEFAULT)
        goto Exit;

    /* QMI_CTL_SET_DATA_FORMAT turns on QoS and selects the underlying QMI link
     * protocol (Ethernet or IP).
     *
     * If QoS is selected, the outgoing data packets must be prepended
     * with a 6-byte QoS flow header.
     */
    DBG_V(DQMI_CTL, ("%s: QMI_CTL_SET_DATA_FORMAT\n", fname));
    qmi_request_reuse(req);
    err = qmi_ctl_set_data_format_req(req, qos, qmi_data_format);
    if (err)
        goto Exit;

    DBG_V(DQMI_CTL, ("%s: set_data_format request wait\n", fname));
    err = qmi_request_wait(req, QMI_REQ_TIMEOUT);

Exit:
    DBG_RUN(DQMI_LINK, DL_INFO,
        qmi_link_dump(__FILE__, __LINE__, ql));

    if (!err && req->err)
    {
        DBG_E(DQMI_CTL, ("%s: response error, %d(%s), qmi_result %s, "
            "qmi_error 0x%x\n", fname, req->err, uwe_str(req->err),
            req->qmi_result == QMI_RESULT_SUCCESS ? "Success" : "Failure",
            req->qmi_error));

        err = req->err;
    }

    qmi_request_free(req);

    if (err)
    {
        DBG_E(DQMI_CTL, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));
        qmi_ctl_link_unconfig(ql);
    }

    return err;
}

void qmi_ctl_link_unconfig(qmi_link_t *ql)
{
    UNUSED_VAR(ql);
}

result_t qmi_ctl_get_client_id(qmi_link_t *ql, qmi_svc_type_t svc_type,
    qmi_client_id_t *client_id)
{
    qmi_request_t *req;
    result_t err;
    DECLARE_FNAME("qmi_ctl_get_client_id");

    DBG_V(DQMI_CTL, ("%s: entered\n", fname));

    if (svc_type == QMI_CTL || svc_type >= QMI_SERVICE_LAST)
        return UWE_INVAL;

    err = qmi_request_alloc(NULL, ql, &req);
    if (err)
        return err;

    err = qmi_ctl_get_client_id_req(req, svc_type);
    if (err)
        goto Exit;

    err = qmi_request_wait(req, QMI_REQ_TIMEOUT);
    if (err)
        goto Exit;

    if (req->err)
    {
        DBG_E(DQMI_CTL, ("%s: response error, %d(%s), qmi_result %s, "
            "qmi_error 0x%x\n", fname, req->err, uwe_str(req->err),
            req->qmi_result == QMI_RESULT_SUCCESS ? "Success" : "Failure",
            req->qmi_error));

        err = req->err;
        goto Exit;
    }

    *client_id = (qmi_client_id_t)req->priv_flags;

Exit:
    DBG_IF(err)
        DBG_E(DQMI_CTL, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));

    qmi_request_free(req);

    return err;
}

result_t qmi_ctl_release_client_id(qmi_link_t *ql, qmi_svc_type_t svc_type,
    qmi_client_id_t client_id)
{
    qmi_request_t *req;
    result_t err;
    DECLARE_FNAME("qmi_ctl_release_client_id");

    if (svc_type == QMI_CTL || svc_type >= QMI_SERVICE_LAST)
        return UWE_INVAL;

    err = qmi_request_alloc(NULL, ql, &req);
    if (err)
        return err;

    err = qmi_ctl_release_client_id_req(req, svc_type, client_id);
    if (err)
        goto Exit;

    err = qmi_request_wait(req, QMI_REQ_TIMEOUT);
    if (err)
        goto Exit;

    if (req->err)
    {
        DBG_E(DQMI_CTL, ("%s: response error, %d(%s), qmi_result %s, "
            "qmi_error 0x%x\n", fname, req->err, uwe_str(req->err),
            req->qmi_result == QMI_RESULT_SUCCESS ? "Success" : "Failure",
            req->qmi_error));

        err = req->err;
        goto Exit;
    }

Exit:
    DBG_IF(err)
        DBG_E(DQMI_CTL, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));

    qmi_request_free(req);

    return err;
}

