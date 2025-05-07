/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */

#include "qmi_internal.h"

result_t qmi_svc_response_result(struct mbuf *m, uint16_t *qmi_result,
    uint16_t *qmi_error)
{
    tlv_response_result_t       tlv;
    result_t                    err = UWE_OK;
    DECLARE_FNAME("qmi_svc_response_result");

    TLV_COPY(m, tlv);   /* on failure, updates 'err' and goes to Exit */

    *qmi_result = ua_get_le16(tlv.qmi_result);
    *qmi_error = ua_get_le16(tlv.qmi_error);

    /* According to 80-VB816-1, Section 4.4.4.
     * If QMI_RESULT_FAILURE is returned, none of the mandatory TLV's will be
     * included in the message. We return an error here, so that the parser
     * will stop looking for other TLV's.
     */
    if (*qmi_result == QMI_RESULT_FAILURE)
    {
        DBG_E(DQMI_GENERAL, ("%s: QMI error 0x%04x\n", fname, *qmi_error));
        err = UWE_PROTO;
    }

Exit:
    return err;
}

result_t qmi_request_alloc(qmi_la_t *qla, qmi_link_t *ql,
    qmi_request_t **req_p)
{
    qmi_request_t *req;
    result_t err;
    DECLARE_FNAME("qmi_request_alloc");

    if (!ql)
        return UWE_INVAL;

    req = (qmi_request_t *)jmalloc(sizeof(qmi_request_t), M_ZERO);
    if (!req)
    {
        DBG_E(DQMI_GENERAL, ("%s: cannot alloc\n", fname));
        return UWE_NOMEM;
    }

    err = jmsleep_init(&req->wait);
    if (err)
    {
        DBG_E(DQMI_GENERAL, ("%s: jmsleep_init failed, %d(%s)\n", fname, err, 
            uwe_str(err)));
        jfree(req);
        return err;
    }

    req->qla = qla;
    req->ql = ql;
    *req_p = req;

    return UWE_OK;
}

void qmi_request_free(qmi_request_t *req)
{
    if (!req)
        return;

    /* Must be no waiter */
    jmsleep_uninit(req->wait);
    jfree(req);
}

void qmi_request_reuse(qmi_request_t *req)
{
    req->err = 0;
    req->qmi_result = 0;
    req->qmi_error = 0;
    req->priv = NULL;
    req->priv_flags = 0;
}

result_t qmi_request_wait(qmi_request_t *req, uint32_t timeout)
{
    result_t err;

    err = jmsleep(req->wait, timeout);

    if (err)
        qmux_request_free(req->ql, req);
    else if (req->qmi_error)
        return UWE_PROTO;

    return err;
}

void qmi_request_done(qmi_request_t *req, result_t err,
    qmi_result_t qmi_result, qmi_error_t qmi_error, void *priv,
    uint32_t priv_flags)
{
    req->err = err;
    req->qmi_result = qmi_result;
    req->qmi_error = qmi_error;
    req->priv = priv;
    req->priv_flags = priv_flags;

    jwakeup(req->wait);
}

result_t qmi_request_send(qmi_request_t *req, qmi_svc_type_t svc_type,
    uint16_t msg_id, struct mbuf *m0)
{
    struct mbuf *m;
    qmi_cp_t    *cp;
    result_t    err;
    DECLARE_FNAME("qmi_request_send");

    m = qmi_prepend_msg_header(m0, msg_id);
    if (!m)
    {
        err = UWE_NOMEM;
        goto Error;
    }

    m0 = m;

    if (svc_type == QMI_CTL)
    {
        cp = &req->ql->ctl_cp;
        req->tid = cp->tid = (uint8_t)(((uint32_t)cp->tid + 1) & 0xff);
    }
    else
    {
        if (!req->qla)
        {
            DBG_E(DQMI_GENERAL, ("%s: qla not set, req %p, svc_type %d\n",
                fname, req, svc_type));
            err = UWE_INVAL;
            goto Error;
        }

        cp = &req->qla->cp[svc_type];
        req->tid = cp->tid = (uint16_t)(((uint32_t)cp->tid + 1) & 0xffff);
    }

    return qmux_send(req->ql, svc_type, cp->client_id, m, req);

Error:
    j_m_freem(m0);
    return err;
}

void qmi_svc_event_notify(qmi_link_t *ql, qmi_svc_type_t svc_type,
    qmi_client_id_t client_id, const qmi_event_t *event)
{
    qmi_la_t *qla;
    DECLARE_FNAME("qmi_svc_event_notify");

    LIST_FOREACH(qla, &qmi_la_list, next)
    {
        qmi_event_item_t *event_item;

        if (qla->ql != ql)
            continue;

        /* Check if broadcast or unicast */
        if ((client_id != QMI_BROADCAST_CLIENT_ID) &&
            (qla->cp[svc_type].client_id != client_id))
        {
            DBG_V(DQMI_GENERAL, ("%s: does not pertain to this client %d\n",
                fname, qla->cp[svc_type].client_id));
            continue;
        }

        if (!(qla->event_bm & event->type))
        {
            DBG_V(DQMI_GENERAL, ("%s: client (%u:%d) ignores events of type 0x%lx\n",
                fname, svc_type, qla->cp[svc_type].client_id, event->type));
            continue;
        }

        DBG_V(DQMI_GENERAL, ("%s: svc_type %d, client %d\n", fname, svc_type,
            client_id));

        event_item = jmalloc(sizeof(*event_item), M_ZERO);
        if (!event_item)
        {
            DBG_E(DQMI_GENERAL, ("%s: can't allocate event structure\n",
                fname));
            return;
        }

        j_memcpy(&event_item->event, event, sizeof(qmi_event_t));
        TAILQ_INSERT_TAIL(&qla->event_q, event_item, next);

        /* Call application event callback */
        if (qla->event_cb)
            qla->event_cb(qla->event_ctx, event);

        /* Break if unicast */
        if (client_id != QMI_BROADCAST_CLIENT_ID)
            break;
    }
}

/* An optimization for the common case of a no data QMI_..._RESP */
void qmi_svc_nodata_resp(qmi_request_t *req, struct mbuf *m)
{
    uint8_t     type;
    result_t    err;
    DECLARE_FNAME("qmi_svc_nodata_resp");

    DBG_V(DQMI_GENERAL, ("%s: entered, req %p\n", fname, req));

    CHECK_MLEN(m, sizeof(type));
    j_m_copydata(m, 0, sizeof(type), &type);

    if (type != TLV_RESPONSE_RESULT)
    {
        DBG_E(DQMI_GENERAL, ("%s: mandatory TLV not found\n", fname));
        err = UWE_PARAM;
        goto Exit;
    }

    err = qmi_svc_response_result(m, &req->qmi_result, &req->qmi_error);

Exit:
    j_m_freem(m);

    DBG_IF(err)
        DBG_E(DQMI_GENERAL, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));

    jwakeup(req->wait);
}

result_t qmi_svc_nodata_req(qmi_request_t *req, qmi_svc_type_t svc_type,
    uint16_t msg_id)
{
    struct mbuf *m;

    m = j_m_gethdr(MT_DATA);
    if (!m)
        return UWE_NOMEM;

    /* Set data pointer to the end of buffer */
    M_ALIGN(m, 0);

    /* No TLVs */
    m->m_pkt_len = m->m_len = 0;

    return qmi_request_send(req, svc_type, msg_id, m);
}

