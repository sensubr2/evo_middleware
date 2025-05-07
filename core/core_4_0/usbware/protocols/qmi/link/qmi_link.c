/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */

#include <qmi_internal.h>

result_t qmi_link_init(void)
{
    DECLARE_FNAME("qmi_link_init");

    DBG_V(DQMI_LINK, ("%s: entered\n", fname));

    return UWE_OK;
}

void qmi_link_uninit(void)
{
    DECLARE_FNAME("qmi_link_uninit");

    DBG_V(DQMI_LINK, ("%s: entered\n", fname));
}

void qmi_link_msg_received(qmi_link_t *ql, uint32_t len_actual, result_t status,
    void *rx_buf)
{
    struct mbuf *m;
    result_t    err;
    DECLARE_FNAME("qmi_link_msg_received");

    if (!ql)
    {
        DBG_E(DQMI_LINK, ("%s: invalid QMI link \n", fname));
        return;
    }

    if (status)
    {
        DBG_E(DQMI_LINK, ("%s: failed getting response, %d(%s)\n", fname,
            status, uwe_str(status)));
        err = status;
        goto Error;
    }

    DBG_V(DQMI_LINK, ("%s: got QMI message, length %ld\n", fname, len_actual));

    if (len_actual)
    {
        m = j_m_gethdr(MT_DATA);
        if (!m)
        {
            DBG_E(DQMI_LINK, ("%s: failed allocating an mbuf\n", fname));
            err = UWE_NOMEM;
            goto Error;
        }

        /* TODO: attach an rx_buf as an "external" buffer to the mbuf */

        /* double casting prevents sign extension */
        err = j_m_copyback(m, 0, (int32_t)(uint32_t)len_actual, rx_buf);

        DBG_RUN(DQMI_LINK, DL_EX_VERBOSE,
            j_m_dbg_dump(__FILE__, __LINE__, m));

        qmux_input(ql, m);
    }

    return;

Error:
    qmux_purge(ql, err);
}

void qmi_link_send_cb(void *buf_h)
{
    if (buf_h)
        jdma_free(buf_h);
}

result_t qmi_link_msg_send(qmi_link_t *ql, qmi_request_t *req)
{
    jdma_handle buf_h;
    mem_desc_h  membuf;
    uint16_t    length;
    result_t    rc;
    DECLARE_FNAME("qmi_link_msg_send");

    if (j_m_length(req->mreq) > UW_MAX_UINT16)
        return UWE_PARAM;

    length = (uint16_t)j_m_length(req->mreq);

    /* TODO: avoid malloc+memcpy */

    rc = jdma_alloc(length, 0, NULL, NULL, 0, &buf_h);
    if (rc)
    {
        DBG_E(DQMI_LINK,("%s: failed to allocate buffer\n", fname));
        return rc;
    }

    membuf = jdma_buffer_get(buf_h);
    j_m_copydata(req->mreq, 0, length, membuf->vaddr);

    /* asynchronous */
    rc = ql->tr->send(ql->tr->tr_priv, membuf, length, qmi_link_send_cb,
        buf_h);

    if (rc)
    {
        DBG_E(DQMI_LINK,("%s: failed to send message\n", fname));
        jdma_free(buf_h);
    }

    return rc;
}

#ifdef DEBUG
void qmi_link_dump(const char *file, int_t line, qmi_link_t *ql)
{
    qmi_svc_type_t i;

    DBG_FUNC("%s:%d: QMI link id: %u %u\n", file, line,
        ql->qmi_link_id.host_link_id,
        ql->qmi_link_id.device_link_id);

    for (i = 0; i < QMI_SERVICE_LAST; i++)
    {
        DBG_FUNC("%s:%d: svc_type %u, version %u.%u, addendum %u.%u\n", file,
            line, i,
            ql->ver[i].major,
            ql->ver[i].minor,
            ql->ver[i].addendum_major,
            ql->ver[i].addendum_minor);
    }
}

void qmi_link_dump_all(const char *file, int_t line)
{
    qmi_link_t  *ql;

    LIST_FOREACH(ql, &qmi_link_list, next)
    {
        qmi_link_dump(file, line, ql);
    }
}
#endif

result_t qmi_host_link_id_new(uint8_t *id)
{
    qmi_link_t  *ql;
    uint8_t     ids[256/8];     /* 256-bit mask */
    uint8_t     byte, bit;

    j_memset(ids, 0, sizeof(ids));

    /* Look for id's already in use */
    LIST_FOREACH(ql, &qmi_link_list, next)
    {
        byte = ql->qmi_link_id.host_link_id >> 3;
        bit = ql->qmi_link_id.host_link_id & 0x7;

        ids[byte] |= 1 << bit;
    }

    /* Find the first id that is not in use */
    for (byte = 0; byte < sizeof(ids); byte++)
    {
        for (bit = 0; bit < 8; bit++)
        {
            if ((ids[byte] & (1 << bit)) == 0)
            {
                *id = (byte << 3) | bit;
                return UWE_OK;
            }
        }
    }

    return UWE_NOMEM;
}

