/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */

#include <qmi_internal.h>

static qmi_link_t *qmi_link_new(qmi_transport_t *tr)
{
    qmi_link_t  *ql;
    uint8_t     id;
    result_t    err;
    DECLARE_FNAME("qmi_link_new");

    err = qmi_host_link_id_new(&id);
    if (err)
        return NULL;

    ql = (qmi_link_t *)jmalloc(sizeof(qmi_link_t), M_ZERO);
    if (!ql)
        return NULL;

    ql->tr = tr;
    TAILQ_INIT(&ql->wait_queue);
    ql->qmi_link_id.host_link_id = id;
    ql->ctl_cp.tid = 0;
    ql->ctl_cp.client_id = QMI_CTL_CLIENT_ID;

    DBG_I(DQMI_LINK, ("%s: host_link_id %d\n", fname, id));

    return ql;
}

result_t qmi_link_attach(qmi_transport_t *tr, qmi_link_t **ql)
{
    qmi_link_t  *ql_new;
    result_t    err;
    DECLARE_FNAME("qmi_link_attach");

    DBG_V(DQMI_LINK, ("%s: entered\n", fname));

    ql_new = qmi_link_new(tr);
    if (!ql_new)
    {
        err = UWE_NOMEM;
        goto Error;
    }

    LIST_INSERT_HEAD(&qmi_link_list, ql_new, next);

    *ql = ql_new;

    return UWE_OK;

Error:
    DBG_E(DQMI_LINK, ("%s: error, %d\n", fname, err));

    if (ql_new)
        qmi_link_detach(ql_new);
    return err;
}

void qmi_link_detach(qmi_link_t *ql)
{
    int_t count = 0;
    qmi_la_t *qla, *tmp;
    DECLARE_FNAME("qmi_link_detach");

    DBG_I(DQMI_LINK, ("%s: entered\n", fname));

    /* All applications should have closed their handles by now.
     * Check if this is indeed the case:
     */
    LIST_FOREACH_SAFE(qla, &qmi_la_list, next, tmp)
    {
        if (qla->ql == ql)
            count++;
    }

    if (count)
    {
        DBG_E(DQMI_LINK, ("%s: %d applications are still open\n", fname,
            count));
        goto Exit;
    }

    qmi_ctl_link_unconfig(ql);

    LIST_REMOVE(ql, next);

    jfree(ql);

Exit:
    DBG_V(DQMI_LINK, ("%s: done\n", fname));
}

