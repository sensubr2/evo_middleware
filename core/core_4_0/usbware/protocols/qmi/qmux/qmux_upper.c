/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */

#include <qmi_internal.h>

/* While the PDU and SDU fields are "packed", the entire structure is not.
 * Hence, the PDU and SDU fields must be copied separately.
 */
typedef struct {
    qmux_pdu_hdr_t              pdu;
    union {
        qmi_ctl_pdu_hdr_t       ctl;    /* QMI CTL service */
        qmi_pdu_hdr_t           qmi;    /* Any other QMI CTL service */
    } sdu;
} qmi_transaction_hdr_t;

static result_t qmi_transaction_hdr_copy(const struct mbuf *m,
    qmi_transaction_hdr_t *hdr);

static qmi_request_t *qmux_find_request(qmi_link_t *ql, qmi_svc_type_t svc_type,
    qmi_client_id_t client_id, uint16_t tid);

result_t qmux_send(qmi_link_t *ql, qmi_svc_type_t svc_type,
    qmi_client_id_t client_id, struct mbuf *m0, qmi_request_t *req)
{
    struct mbuf                 *m = NULL;
    qmi_transaction_hdr_t       hdr;
    uint8_t                     size;
    result_t                    err;
    DECLARE_FNAME("qmux_send");

    if ((svc_type == QMI_CTL && client_id != QMI_CTL_CLIENT_ID) ||
        (svc_type != QMI_CTL && !client_id))
    {
        DBG_E(DQMI_QMUX, ("%s: bad client_id %d for svc_type %d\n", fname,
            client_id, svc_type));
        j_m_freem(m0);
        return UWE_INVAL;
    }

    if (svc_type == QMI_CTL)
    {
        size = sizeof(qmi_ctl_pdu_hdr_t);
        hdr.sdu.ctl.ctl_flags = QMI_CTL_PDU_REQUEST;
        hdr.sdu.ctl.transaction_id = (uint8_t)req->tid;
    }
    else
    {
        size = sizeof(qmi_pdu_hdr_t);
        hdr.sdu.qmi.ctl_flags = QMI_PDU_REQUEST;
        ua_set_le16(hdr.sdu.qmi.transaction_id, req->tid);
    }

    size += sizeof(qmux_pdu_hdr_t);

    hdr.pdu.type = IF_QMUX;

    /* total length excluding the "type" byte */
    ua_set_le16(hdr.pdu.length, j_m_length(m0) + size - 1);

    hdr.pdu.ctl_flags = QMUX_PDU_CONTROL_POINT;
    hdr.pdu.svc_type = svc_type;
    hdr.pdu.client_id = client_id;

    m = j_m_prepend(m0, size);
    if (!m)
    {
        j_m_freem(m0);
        return UWE_NOMEM;
    }

    j_m_copyback(m, 0, size, &hdr);

    DBG_V(DQMI_QMUX, ("%s: enqueue req %p, m %p, client_id %d, tid %d\n", fname,
        req, m, client_id, req->tid));
    DBG_RUN(DQMI_QMUX, DL_EX_VERBOSE, j_m_dbg_dump(__FILE__, __LINE__, m));

    /* Remember this request in a queue untill the corresponding response
     * arrives */
    TAILQ_INSERT_TAIL(&ql->wait_queue, req, next);
    req->mreq = m;

    err = qmi_link_msg_send(ql, req);
    if (err)
    {
        DBG_E(DQMI_QMUX, ("%s: qmi_link_msg_send failed %d(%s)\n", fname, err,
            uwe_str(err)));
        qmux_request_free(ql, req);
    }

    return err;
}

void qmux_request_free(qmi_link_t *ql, qmi_request_t *req)
{
    DECLARE_FNAME("qmux_request_free");

    DBG_V(DQMI_QMUX, ("%s: dequeue req %p, m %p\n", fname, req, req->mreq));

    TAILQ_REMOVE(&ql->wait_queue, req, next);
    j_m_freem(req->mreq);
    req->mreq = NULL;
}

void qmux_purge(qmi_link_t *ql, result_t err)
{
    qmi_request_t   *req;
    DECLARE_FNAME("qmux_purge");

    DBG_I(DQMI_QMUX, ("%s: entered err=%d(%s)\n", fname, err, uwe_str(err)));

    while ((req = TAILQ_FIRST(&ql->wait_queue)) != NULL)
    {
        qmux_request_free(ql, req);
        qmi_request_done(req, err, QMI_RESULT_FAILURE, QMI_ERR_ABORTED, NULL,
            0);
    }
}

void qmux_input(qmi_link_t *ql, struct mbuf *m)
{
    qmi_transaction_hdr_t       hdr;
    qmi_svc_type_t              svc_type;
    qmi_client_id_t             client_id;
    uint8_t                     ctl_flags;
    qmi_request_t               *req = NULL;
    uint16_t                    tid;
    result_t                    err;
    DECLARE_FNAME("qmux_input");

    err = qmi_transaction_hdr_copy(m, &hdr);
    if (err)
        return;

    if (hdr.pdu.type != IF_QMUX ||
        (hdr.pdu.ctl_flags & QMUX_PDU_SERVICE) == 0 ||
        hdr.pdu.svc_type >= QMI_SERVICE_LAST)
    {
        DBG_E(DQMI_QMUX, ("%s: bad QMUX PDU header\n", fname));
        goto Error;
    }

    svc_type = hdr.pdu.svc_type;
    client_id = hdr.pdu.client_id;

    /* Parse QMI service header */
    if (svc_type == QMI_CTL)
    {
        ctl_flags = hdr.sdu.ctl.ctl_flags << 1;
        tid = hdr.sdu.ctl.transaction_id;

        j_m_adj(m, sizeof(hdr.pdu) + sizeof(hdr.sdu.ctl));
    }
    else
    {
        ctl_flags = hdr.sdu.qmi.ctl_flags;
        tid = ua_get_le16(hdr.sdu.qmi.transaction_id);

        j_m_adj(m, sizeof(hdr.pdu) + sizeof(hdr.sdu.qmi));
    }

    switch (ctl_flags & QMI_PDU_TYPE)
    {
        case QMI_PDU_RESPONSE:
        {
            /* If it's a "response", find the matching "request" */
            req = qmux_find_request(ql, svc_type, client_id, tid);
            if (!req)
            {
                DBG_E(DQMI_QMUX, ("%s: no matching transaction, svc_type %d, "
                    "client_id %d, tid %d\n", fname, svc_type, client_id, tid));
                goto Error;
            }

            qmux_request_free(ql, req);

            break;
        }

        case QMI_PDU_INDICATION:
            break;

        default:
            /* The incoming message is not a "response" or an "indication" */

            DBG_E(DQMI_QMUX, ("%s: bad ctl_flags %x, service %d\n", fname,
                ctl_flags, svc_type));
            goto Error;
    }

    /* Dispatch according to the service type */
    switch (svc_type)
    {
    case QMI_CTL:
        qmi_ctl_input(ql, client_id, tid, req, m);
        break;

    case QMI_WDS:
        qmi_wds_input(ql, client_id, tid, req, m);
        break;

#ifdef CONFIG_QMI_DMS
    case QMI_DMS:
        qmi_dms_input(ql, client_id, tid, req, m);
        break;
#endif

#ifdef CONFIG_QMI_DMS
    case QMI_NAS:
        qmi_nas_input(ql, client_id, tid, req, m);
        break;
#endif

    default:
        DBG_E(DQMI_QMUX, ("%s: svc_type %d not supported\n", fname, svc_type));
        goto Error;
    }

    /* Success */
    return;

Error:
    /* NULL safe */
    j_m_freem(m);
}

static result_t qmi_transaction_hdr_copy(const struct mbuf *m,
    qmi_transaction_hdr_t *hdr)
{
    int32_t off, size;
    DECLARE_FNAME("qmi_transaction_hdr_copy");

    /*
     * Copy QMUX PDU header
     */
    off = 0;
    size = sizeof(qmux_pdu_hdr_t);

    if (j_m_length(m) < size)
    {
        DBG_E(DQMI_QMUX, ("%s: bad length %lu, (QMUX PDU)\n", fname,
            j_m_length(m)));
        return UWE_INVAL;
    }

    j_m_copydata(m, off, size, &hdr->pdu);

    /*
     * Copy QMUX SDU header
     */
    off = size;

    if (hdr->pdu.svc_type == QMI_CTL)
        size = sizeof(qmi_ctl_pdu_hdr_t);
    else
        size = sizeof(qmi_pdu_hdr_t);

    if (j_m_length(m) < size)
    {
        DBG_E(DQMI_QMUX, ("%s: bad length %lu, (QMUX SDU)\n", fname,
            j_m_length(m)));
        return UWE_INVAL;
    }

    j_m_copydata(m, off, size, &hdr->sdu);

    return UWE_OK;
}

static qmi_request_t *qmux_find_request(qmi_link_t *ql, qmi_svc_type_t svc_type,
    qmi_client_id_t client_id, uint16_t tid)
{
    qmi_transaction_hdr_t       hdr;
    uint16_t                    _tid;
    qmi_request_t               *req;
    DECLARE_FNAME("qmux_find_request");

    TAILQ_FOREACH(req, &ql->wait_queue, next)
    {
        /* Copy QMUX PDU header and QMI transaction header */
        qmi_transaction_hdr_copy(req->mreq, &hdr);

        if (hdr.pdu.svc_type == QMI_CTL)
            _tid = hdr.sdu.ctl.transaction_id;
        else
            _tid = ua_get_le16(hdr.sdu.qmi.transaction_id);

        DBG_X(DQMI_QMUX, ("%s: m %p, svc_type %d, client_id %d, tid %d\n",
            fname, req->mreq, hdr.pdu.svc_type, hdr.pdu.client_id, _tid));

        if (hdr.pdu.svc_type == svc_type &&
            hdr.pdu.client_id == client_id &&
            _tid == tid)
        {
            return req;
        }
    }

    return NULL;
}

