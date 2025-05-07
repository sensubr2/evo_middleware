/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */

#include <qmi_internal.h>
#include <qmi_kernel_api.h>

/*
 * API for kernel mode portion of the QMI stack.
 * This API is expected to be used by a kernel mode layer that resides
 * above kernel mode portion of the QMI stack and below the user mode portion
 * of the QMI stack.
 */

#define DBG_REQ_E(req) \
    DBG_E(DQMI_APP, ("%s: response error, %d(%s), qmi_result %s, " \
        "qmi_error 0x%x\n", fname, req->err, uwe_str(req->err), \
        req->qmi_result == QMI_RESULT_SUCCESS ? "Success" : "Failure", \
        req->qmi_error))

typedef result_t (*qmi_func_t)(qmi_request_t *);

static result_t qmik_start_network_abort(qmi_la_t *qla, qmi_error_t *qmi_error);

static result_t qmik_req(qmi_la_h qla, qmi_func_t qmi_func, void *priv,
    uint32_t priv_flags, uint32_t *priv_flags_new, qmi_error_t *qmi_error);

static qmi_la_t *qmi_la_new(qmi_link_t *ql, qmi_event_cb_t ev_cb, void *ev_ctx)
{
    qmi_la_t    *qla;
    DECLARE_FNAME("qmi_la_new");

    qla = (qmi_la_t *)jmalloc(sizeof(qmi_la_t), M_ZERO);
    if (!qla)
        return NULL;

    qla->event_cb = ev_cb;
    qla->event_ctx = ev_ctx;

    TAILQ_INIT(&qla->event_q);

    qla->ql = ql;
    return qla;
}

static void qmi_la_delete(qmi_la_t *qla)
{
    qmi_event_item_t *event_item;

    while ((event_item = TAILQ_FIRST(&qla->event_q)) != NULL)
    {
        TAILQ_REMOVE(&qla->event_q, event_item, next);
        jfree(event_item);
    }

    jfree(qla);
}

/* Open control points, can be called multiple times for the same link */
result_t qmik_link_open(qmi_link_t *ql, qmi_la_t **qla_p,
    qmi_event_cb_t event_cb, void *cb_priv)
{
    qmi_svc_type_t      i;
    qmi_la_t            *qla;
    result_t            err;
    DECLARE_FNAME("qmik_link_open");

    DBG_I(DQMI_APP, ("%s: entered\n", fname));

    qla = qmi_la_new(ql, event_cb, cb_priv);
    if (!qla)
    {
        err = UWE_NOMEM;
        goto Exit;
    }

    LIST_INSERT_HEAD(&qmi_la_list, qla, next);

    /* Skip QMI_CTL, because it has a constant client ID */
    /* TODO: loop till QMI_SERVICE_LAST and skip unsupported service */
    for (i = QMI_WDS; i <= QMI_NAS; i++)
    {
        err = qmi_ctl_get_client_id(qla->ql, i, &qla->cp[i].client_id);
        if (err)
            goto Exit;
    }

    *qla_p = qla;

    DBG_I(DQMI_APP, ("%s: client ids [%d %d %d %d]\n", fname,
        qla->cp[QMI_CTL].client_id,
        qla->cp[QMI_WDS].client_id,
        qla->cp[QMI_DMS].client_id,
        qla->cp[QMI_NAS].client_id));

Exit:
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));
        if (qla)
            qmik_link_close(qla);
    }
    return err;
}

/* Close control points that were created in qmi_link_open */
void qmik_link_close(qmi_la_t *qla)
{
    qmi_svc_type_t i;
    DECLARE_FNAME("qmik_link_close");

    qmik_link_abort(qla);

    DBG_I(DQMI_APP, ("%s: client ids [%d %d %d %d]\n", fname,
        qla->cp[QMI_CTL].client_id,
        qla->cp[QMI_WDS].client_id,
        qla->cp[QMI_DMS].client_id,
        qla->cp[QMI_NAS].client_id));

    /* Skip QMI_CTL, because it has a constant client ID */
    for (i = QMI_WDS; i < QMI_SERVICE_LAST; i++)
    {
        if (qla->cp[i].client_id)
            qmi_ctl_release_client_id(qla->ql, i, qla->cp[i].client_id);
    }

    LIST_REMOVE(qla, next);

    qmi_la_delete(qla);

    DBG_I(DQMI_APP, ("%s: done\n", fname));
}

void qmik_link_abort(qmi_la_t *qla)
{
    qmi_error_t qmi_error;

    (void)qmik_start_network_abort(qla, &qmi_error);
#ifdef CONFIG_QMI_NAS
    (void)qmik_network_scan_abort(qla, &qmi_error);
#endif
}

result_t qmik_set_events(qmi_la_t *qla, qmi_set_event_params_t *ep)
{
    qmi_error_t         qmi_error;
    result_t            err;
    uint32_t            old_event_bm;
    DECLARE_FNAME("qmik_set_events");

    DBG_V(DQMI_APP, ("%s: entered, event_bm 0x%lx, stats_interval %d, "
        "stats_bm 0x%x, thresholds %d [%d,%d,%d,%d,%d]\n", fname,
        ep->event_bm, ep->stats_interval, ep->stats_bm, ep->rssi_thresholds_n,
        (int_t)ep->rssi_thresholds[0], (int_t)ep->rssi_thresholds[1],
        (int_t)ep->rssi_thresholds[2], (int_t)ep->rssi_thresholds[3],
        (int_t)ep->rssi_thresholds[4]));

    old_event_bm = qla->event_bm;
    qla->event_bm = ep->event_bm;

    /* Turn on/off QMI_EV_CHANNEL_RATE, QMI_EV_STATS, QMI_EV_BEARER_TECH,
     * QMI_EV_DORMANCY_STATUS */
    err = qmik_req(qla, qmi_wds_set_event_report_req, ep, 0, NULL,
        &qmi_error);
    if (err || qmi_error)
        goto Error;

#ifdef CONFIG_QMI_DMS
    /* Turn on/off QMI_EV_POWER_STATE, QMI_EV_PIN_STATUS */
    err = qmik_req(qla, qmi_dms_set_event_report, ep, 0, NULL,
        &qmi_error);
    if (err || qmi_error)
        goto Error;
#endif

#ifdef CONFIG_QMI_NAS
    /* Turn on/off QMI_EV_RSSI */
    err = qmik_req(qla, qmi_nas_set_event_report, ep, 0, NULL,
        &qmi_error);
    if (err || qmi_error)
        goto Error;
#endif

    return UWE_OK;

Error:
    qla->event_bm = old_event_bm;

    DBG_E(DQMI_APP, ("%s: error %d(%s), qmi_error 0x%x\n", fname, err,
        uwe_str(err), qmi_error));
    return err ? err : UWE_PROTO;
}

void qmik_get_version_info(qmi_la_t *qla, qmi_svc_version_t *ver)
{
    if (!qla || !ver)
        return;

    j_memcpy(ver, qla->ql->ver, sizeof(qla->ql->ver));
}

result_t qmik_start_network(qmi_la_t *qla, qmi_start_network_t *s,
    qmi_call_end_reason_t *call_end_reason, qmi_error_t *qmi_error)
{
    qmi_request_t       *req = NULL;
    result_t            err;
    DECLARE_FNAME("qmik_start_network");

    *qmi_error = QMI_ERR_NONE;

    err = qmi_request_alloc(qla, qla->ql, &req);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: cannot allocate a request, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    qla->pending_start_req = req;

    err = qmi_wds_start_network_req(req, s->param_bm, &s->param, s->apn_name,
        s->username, s->password);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: request error, %d(%s)\n", fname, err, 
            uwe_str(err)));
        goto Exit;
    }

    /* Since QMI_WDS_START_NETWORK_INTERFACE may take quite a while to respond,
     * we don't use the default timeout, but the one provided by the user */
    err = qmi_request_wait(req, s->timeout);

    /* TODO: change like other requests, using dedicated struct and priv */
    *call_end_reason = (qmi_call_end_reason_t)req->priv_flags;
    qla->pkt_data_handle = (uint32_t)req->priv;

    /* UWE_PROTO is set when QMI response returns a QMI error code */
    if (err == UWE_PROTO || req->err == UWE_PROTO)
    {
        *qmi_error = req->qmi_error;
        goto Exit;
    }

    if (err)
    {
        DBG_E(DQMI_APP, ("%s: wait error, %d(%s)\n", fname, err, uwe_str(err)));
        goto Exit;
    }

    DBG_I(DQMI_APP, ("%s: done, pkt_data_handle 0x%08lx, call_end_reason %d\n",
        fname, qla->pkt_data_handle, *call_end_reason));

Exit:
    qla->pending_start_req = NULL;

    if (req)
        qmi_request_free(req);

    return err;
}

static result_t qmik_start_network_abort(qmi_la_t *qla, qmi_error_t *qmi_error)
{
    result_t err;
    DECLARE_FNAME("qmik_start_network_abort");

    if (!qla->pending_start_req)
    {
        DBG_V(DQMI_APP, ("%s: nothing to do\n", fname));
        return UWE_OK;
    }

    err = qmik_req(qla, qmi_wds_abort_req, qla->pending_start_req, 0, NULL,
        qmi_error);
    if (err || *qmi_error)
        return err;

    qla->pending_start_req = NULL;
    return UWE_OK;
}

result_t qmik_stop_network(qmi_la_t *qla, qmi_error_t *qmi_error)
{
    result_t err;
    DECLARE_FNAME("qmik_stop_network");

    /* If already connected, stop the connection.
     * If there is a connect request in progress, abort it.
     */
    if (!qla->pkt_data_handle)
    {
        if (qla->pending_start_req)
            return qmik_start_network_abort(qla, qmi_error);

        DBG_V(DQMI_APP, ("%s: nothing to do\n", fname));
        return UWE_OK;
    }

    if (qla->pending_start_req)
        DBG_W(DQMI_APP, ("%s: warning, connected but a request is pending\n",
            fname));

    err = qmik_req(qla, qmi_wds_stop_network_req,
        (uint32_t *)&qla->pkt_data_handle, 0, NULL, qmi_error);
    if (err || *qmi_error)
        return err;

    DBG_I(DQMI_APP, ("%s: disconnected, pkt_data_handle 0x%08lx\n", fname,
        qla->pkt_data_handle));
    qla->pkt_data_handle = 0;

    return err;
}

result_t qmik_get_conn_status(qmi_la_t *qla, qmi_conn_status_t *conn_status,
    qmi_error_t *qmi_error)
{
    return qmik_req(qla, qmi_wds_get_pkt_srvc_status_req, conn_status, 0, NULL,
        qmi_error);
}

result_t qmik_get_conn_rate(qmi_la_t *qla, qmi_channel_rate_t *rate,
    qmi_error_t *qmi_error)
{
    return qmik_req(qla, qmi_wds_get_current_channel_rate_req, rate, 0, NULL,
        qmi_error);
}

result_t qmik_get_conn_stats(qmi_la_h qla, qmi_conn_stats_t *stats,
    uint8_t stats_bm, qmi_error_t *qmi_error)
{
    return qmik_req(qla, qmi_wds_get_pkt_stats_req, stats, stats_bm,
        NULL, qmi_error);
}

result_t qmik_go_dormant(qmi_la_t *qla, qmi_error_t *qmi_error)
{
    return qmik_req(qla, qmi_wds_go_dormant_req, NULL, 0, NULL, qmi_error);
}

result_t qmik_profile_create(qmi_la_t *qla, qmi_profile_create_t *s,
    qmi_profile_identifier_t *profile_id)
{
    qmi_request_t       *req = NULL;
    result_t            err;
    DECLARE_FNAME("qmik_profile_create");

    DBG_V(DQMI_APP, ("%s: entered\n", fname));

    err = qmi_request_alloc(qla, qla->ql, &req);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: cannot allocate a request, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    req->priv = profile_id;

    err = qmi_wds_create_profile_req(req, &s->profile, s->profile_bm,
        s->profile_type);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: request error, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    err = qmi_request_wait(req, QMI_REQ_TIMEOUT);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: wait error, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    if (req->err)
    {
        DBG_REQ_E(req);

        err = req->err;
        goto Exit;
    }

    DBG_V(DQMI_APP, ("%s: success, profile_id (%u:%u)\n", fname,
        profile_id->profile_type, profile_id->profile_index));

Exit:
    if (req)
        qmi_request_free(req);

    return err;
}

result_t qmik_profile_modify(qmi_la_t *qla, qmi_profile_create_t *s)
{
    qmi_request_t               *req = NULL;
    result_t                    err;
    qmi_profile_identifier_t    profile_id;
    DECLARE_FNAME("qmik_profile_modify");

    DBG_V(DQMI_APP, ("%s: entered\n", fname));

    err = qmi_request_alloc(qla, qla->ql, &req);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: cannot allocate a request, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    profile_id.profile_type = s->profile_type;
    profile_id.profile_index = s->profile_index;
    err = qmi_wds_modify_profile_req(req, &s->profile, s->profile_bm,
        &profile_id);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: request error, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    err = qmi_request_wait(req, QMI_REQ_TIMEOUT);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: wait error, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    if (req->err)
    {
        DBG_REQ_E(req);

        err = req->err;
        goto Exit;
    }

    DBG_V(DQMI_APP, ("%s: success, profile_id (%u:%u)\n", fname,
        profile_id.profile_type, profile_id.profile_index));

Exit:
    if (req)
        qmi_request_free(req);

    return err;
}

result_t qmik_profile_delete(qmi_la_t *qla,
    qmi_profile_identifier_t *profile_id)
{
    qmi_request_t       *req = NULL;
    result_t            err;
    DECLARE_FNAME("qmik_profile_delete");

    DBG_V(DQMI_APP, ("%s: entered\n", fname));

    err = qmi_request_alloc(qla, qla->ql, &req);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: cannot allocate a request, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    err = qmi_wds_delete_profile_req(req, profile_id);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: request error, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    err = qmi_request_wait(req, QMI_REQ_TIMEOUT);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: wait error, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    if (req->err)
    {
        DBG_REQ_E(req);

        err = req->err;
        goto Exit;
    }

    DBG_V(DQMI_APP, ("%s: success, profile_id (%u:%u)\n", fname,
        profile_id->profile_type, profile_id->profile_index));

Exit:
    if (req)
        qmi_request_free(req);

    return err;
}

result_t qmik_profile_get_list(qmi_la_t *qla, qmi_profile_desc_t desc[],
    uint8_t desc_n, uint8_t *desc_n_actual)
{
    qmi_request_t       *req = NULL;
    result_t            err;
    DECLARE_FNAME("qmik_profile_get_list");

    DBG_V(DQMI_APP, ("%s: entered\n", fname));

    err = qmi_request_alloc(qla, qla->ql, &req);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: cannot allocate a request, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    req->priv = desc;
    req->priv_flags = desc_n;

    err = qmi_wds_get_profile_list_req(req);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: request error, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    err = qmi_request_wait(req, QMI_REQ_TIMEOUT);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: wait error, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    if (req->err)
    {
        DBG_REQ_E(req);

        err = req->err;
        goto Exit;
    }

    if (desc_n_actual)
        *desc_n_actual = (uint8_t)req->priv_flags;

    DBG_V(DQMI_APP, ("%s: actual number of profiles %u\n", fname,
        *desc_n_actual));

Exit:
    if (req)
        qmi_request_free(req);

    return err;
}

result_t qmik_profile_get(qmi_la_t *qla, qmi_profile_t *profile,
    qmi_profile_identifier_t *profile_id)
{
    qmi_request_t       *req = NULL;
    result_t            err;
    DECLARE_FNAME("qmik_profile_get");

    DBG_V(DQMI_APP, ("%s: entered\n", fname));

    err = qmi_request_alloc(qla, qla->ql, &req);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: cannot allocate a request, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    j_memset(profile, 0, sizeof(*profile));
    req->priv = profile;

    err = qmi_wds_get_profile_settings_req(req, profile_id);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: request error, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    err = qmi_request_wait(req, QMI_REQ_TIMEOUT);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: wait error, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    if (req->err)
    {
        DBG_REQ_E(req);

        err = req->err;
        goto Exit;
    }

    DBG_V(DQMI_APP, ("%s: success, profile_id (%u:%u)\n", fname,
        profile_id->profile_type, profile_id->profile_index));

Exit:
    if (req)
        qmi_request_free(req);

    return err;
}

result_t qmik_profile_get_default(qmi_la_t *qla, qmi_profile_t *profile,
    uint8_t profile_type)
{
    qmi_request_t       *req = NULL;
    result_t            err;
    DECLARE_FNAME("qmik_profile_get_default");

    DBG_V(DQMI_APP, ("%s: entered\n", fname));

    err = qmi_request_alloc(qla, qla->ql, &req);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: cannot allocate a request, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    j_memset(profile, 0, sizeof(*profile));
    req->priv = profile;

    err = qmi_wds_get_default_settings_req(req, profile_type);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: request error, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    err = qmi_request_wait(req, QMI_REQ_TIMEOUT);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: wait error, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    if (req->err)
    {
        DBG_REQ_E(req);

        err = req->err;
        goto Exit;
    }

    DBG_V(DQMI_APP, ("%s: success, profile_type (%u)\n", fname, profile_type));

Exit:
    if (req)
        qmi_request_free(req);

    return err;
}

result_t qmik_get_runtime_settings(qmi_la_t *qla,
    qmi_runtime_settings_t *settings, uint32_t settings_bm)
{
    qmi_request_t       *req = NULL;
    result_t            err;
    DECLARE_FNAME("qmik_get_runtime_settings");

    err = qmi_request_alloc(qla, qla->ql, &req);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: cannot allocate a request, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    j_memset(settings, 0, sizeof(*settings));
    req->priv = settings;
    err = qmi_wds_get_runtime_settings_req(req, settings_bm);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: request error, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    err = qmi_request_wait(req, QMI_REQ_TIMEOUT);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: wait error, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    if (req->err)
    {
        DBG_REQ_E(req);

        err = req->err;
        goto Exit;
    }

    DBG_V(DQMI_APP, ("%s: success\n", fname));

Exit:
    if (req)
        qmi_request_free(req);

    return err;
}

result_t qmik_get_call_duration(qmi_la_t *qla, qmi_call_duration_t *s)
{
    qmi_request_t       *req = NULL;
    result_t            err;
    DECLARE_FNAME("qmik_get_call_duration");

    err = qmi_request_alloc(qla, qla->ql, &req);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: cannot allocate a request, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    j_memset(s, 0, sizeof(*s));
    req->priv = s->msec;
    err = qmi_wds_get_call_duration_req(req);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: request error, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    err = qmi_request_wait(req, QMI_REQ_TIMEOUT);
    if (err)
    {
        if (err == UWE_PROTO && req->qmi_error == QMI_ERR_OUT_OF_CALL)
        {
            err = UWE_OK;
        }
        else
        {
            DBG_E(DQMI_APP, ("%s: wait error, %d(%s)\n", fname, err,
                uwe_str(err)));
            goto Exit;
        }
    }

    if (req->err)
    {
        DBG_REQ_E(req);

        err = req->err;
        goto Exit;
    }

    s->is_connected = req->priv_flags ? 1 : 0;
    DBG_V(DQMI_APP, ("%s: success: %sconnected\n", fname, s->is_connected ? 
        "" : "not "));

Exit:
    if (req)
        qmi_request_free(req);

    return err;
}

result_t qmik_get_conn_data_bearer(qmi_la_t *qla,
    qmi_data_bearer_tech_t *bearer)
{
    qmi_request_t       *req = NULL;
    result_t            err;
    DECLARE_FNAME("qmik_get_conn_data_bearer");

    err = qmi_request_alloc(qla, qla->ql, &req);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: cannot allocate a request, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    j_memset(bearer, 0, sizeof(*bearer));
    req->priv = bearer;
    err = qmi_wds_get_current_data_bearer_req(req);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: request error, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    err = qmi_request_wait(req, QMI_REQ_TIMEOUT);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: wait error, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    if (req->err)
    {
        DBG_REQ_E(req);

        err = req->err;
        goto Exit;
    }

    DBG_V(DQMI_APP, ("%s: success\n", fname));

Exit:
    if (req)
        qmi_request_free(req);

    return err;
}

#ifdef CONFIG_QMI_DMS
result_t qmik_get_device_mfr(qmi_la_h qla, uint8_t *buf,
    uint16_t length, uint16_t *actual_length, qmi_error_t *qmi_error)
{
    uint32_t tmp = 0;
    result_t err;

    err = qmik_req(qla, qmi_dms_get_device_mfr, buf, length, &tmp, qmi_error);
    if (actual_length && !err && !qmi_error)
        *actual_length = (uint16_t)tmp;

    return err;
}

result_t qmik_get_device_model_id(qmi_la_h qla, uint8_t *buf,
    uint16_t length, uint16_t *actual_length, qmi_error_t *qmi_error)
{
    uint32_t tmp = 0;
    result_t err;

    err = qmik_req(qla, qmi_dms_get_device_model_id, buf, length, &tmp,
        qmi_error);
    if (actual_length && !err && !qmi_error)
        *actual_length = (uint16_t)tmp;

    return err;
}

result_t qmik_get_device_rev_id(qmi_la_h qla, uint8_t *buf,
    uint16_t length, uint16_t *actual_length, qmi_error_t *qmi_error)
{
    uint32_t tmp = 0;
    result_t err;

    err = qmik_req(qla, qmi_dms_get_device_rev_id, buf, length, &tmp,
        qmi_error);
    if (actual_length && !err && !qmi_error)
        *actual_length = (uint16_t)tmp;

    return err;
}

result_t qmik_get_msisdn(qmi_la_h qla, uint8_t *buf,
    uint16_t length, uint16_t *actual_length, qmi_error_t *qmi_error)
{
    uint32_t tmp = 0;
    result_t err;

    err = qmik_req(qla, qmi_dms_get_msisdn, buf, length, &tmp, qmi_error);
    if (actual_length && !err && !qmi_error)
        *actual_length = (uint16_t)tmp;

    return err;
}

result_t qmik_get_device_hardware_rev(qmi_la_h qla, uint8_t *buf,
    uint16_t length, uint16_t *actual_length, qmi_error_t *qmi_error)
{
    uint32_t tmp = 0;
    result_t err;

    err = qmik_req(qla, qmi_dms_get_device_hardware_rev, buf, length, &tmp,
        qmi_error);
    if (actual_length && !err && !qmi_error)
        *actual_length = (uint16_t)tmp;

    return err;
}

result_t qmik_get_device_serial_numbers(qmi_la_h qla,
    qmi_device_serial_numbers_t *sn, qmi_error_t *qmi_error)
{
    return qmik_req(qla, qmi_dms_get_device_serial_numbers, sn, 0, NULL,
        qmi_error);
}

result_t qmik_uim_get_pin_status(qmi_la_h qla, qmi_pin_status_t *pin_status,
    qmi_error_t *qmi_error)
{
    return qmik_req(qla, qmi_dms_uim_get_pin_status, pin_status, 0, NULL,
        qmi_error);
}

result_t qmik_uim_pin_operation(qmi_la_h qla, qmi_pin_op_t *pin_op,
    qmi_error_t *qmi_error)
{
    qmi_func_t func;

    switch (pin_op->op)
    {
    case QMI_PIN_OP_ENABLE:
    case QMI_PIN_OP_DISABLE:
        func = qmi_dms_uim_set_pin_protection;
        break;
    case QMI_PIN_OP_VERIFY:
        func = qmi_dms_uim_verify_pin;
        break;
    case QMI_PIN_OP_UNBLOCK:
        func = qmi_dms_uim_unblock_pin;
        break;
    case QMI_PIN_OP_CHANGE:
        func = qmi_dms_uim_change_pin;
        break;
    default:
        return UWE_INVAL;
    }

    return qmik_req(qla, func, pin_op, 0, NULL, qmi_error);
}

result_t qmik_get_operating_mode(qmi_la_h qla, qmi_operating_mode_t *mode,
    qmi_error_t *qmi_error)
{
    return qmik_req(qla, qmi_dms_get_operating_mode, mode, 0, NULL,
        qmi_error);
}

result_t qmik_set_operating_mode(qmi_la_h qla, qmi_operating_mode_t mode,
    qmi_error_t *qmi_error)
{
    return qmik_req(qla, qmi_dms_set_operating_mode, &mode, 0, NULL,
        qmi_error);
}

#endif /* CONFIG_QMI_DMS */

#ifdef CONFIG_QMI_NAS
result_t qmik_network_scan_abort(qmi_la_t *qla,
    qmi_error_t *qmi_error)
{
    result_t err;
    DECLARE_FNAME("qmik_network_scan_abort");

    if (!qla->pending_network_scan_req)
    {
        DBG_V(DQMI_APP, ("%s: nothing to do\n", fname));
        return UWE_OK;
    }

    err = qmik_req(qla, qmi_nas_abort, qla->pending_network_scan_req, 0,
        NULL, qmi_error);
    if (err || *qmi_error)
        return err;

    qla->pending_network_scan_req = NULL;
    return UWE_OK;
}

result_t qmik_get_home_network(qmi_la_h qla,
    qmi_mobile_network_t *home_network, qmi_error_t *qmi_error)
{
    return qmik_req(qla, qmi_nas_get_home_network, home_network, 0, NULL,
        qmi_error);
}

result_t qmik_get_serving_system(qmi_la_h qla,
    qmi_serving_system_t *serving_system, qmi_error_t *qmi_error)
{
    return qmik_req(qla, qmi_nas_get_serving_system, serving_system, 0, NULL,
        qmi_error);
}

result_t qmik_get_rssi(qmi_la_h qla, qmi_rssi_t *rssi,
    qmi_error_t *qmi_error)
{
    return qmik_req(qla, qmi_nas_get_signal_strength, rssi, 0, NULL, qmi_error);
}

result_t qmik_initiate_network_register(qmi_la_h qla,
    qmi_network_register_t *net_reg, qmi_error_t *qmi_error)
{
    return qmik_req(qla, qmi_nas_initiate_network_register, net_reg, 0, NULL,
        qmi_error);
}

result_t qmik_initiate_attach(qmi_la_h qla, qmi_ps_attach_action_t attach,
    qmi_error_t *qmi_error)
{
    return qmik_req(qla, qmi_nas_initiate_attach, &attach, 0, NULL,
        qmi_error);
}

result_t qmik_perform_network_scan(qmi_la_t *qla,
    qmi_net_scan_info_t *net_info, uint32_t net_info_n,
    uint32_t *actual_net_info_n, qmi_error_t *qmi_error)
{
    qmi_request_t       *req = NULL;
    result_t            err;
    DECLARE_FNAME("qmik_perform_network_scan");

    *qmi_error = QMI_ERR_NONE;

    err = qmi_request_alloc(qla, qla->ql, &req);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: cannot allocate a request, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    req->priv = net_info;
    req->priv_flags = net_info_n;

    qla->pending_network_scan_req = req;

    err = qmi_nas_perform_network_scan(req);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: request error, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    /* Since QMI_NAS_PERFORM_NETWORK_SCAN may take quite a while to respond,
     * we don't use the default timeout, but QMI_NET_SCAN_TIMEOUT */
    err = qmi_request_wait(req, QMI_NET_SCAN_TIMEOUT);

    /* UWE_PROTO is set when QMI response returns a QMI error code */
    if (err == UWE_PROTO || req->err == UWE_PROTO)
    {
        *qmi_error = req->qmi_error;
        goto Exit;
    }

    if (err)
    {
        DBG_E(DQMI_APP, ("%s: wait error, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    if (req->err)
    {
        DBG_REQ_E(req);

        err = req->err;
        goto Exit;
    }

    if (actual_net_info_n)
        *actual_net_info_n = req->priv_flags;

    DBG_V(DQMI_APP, ("%s: success\n", fname));

Exit:
    qla->pending_network_scan_req = NULL;

    if (req)
        qmi_request_free(req);

    return err;
}
#endif /* CONFIG_QMI_NAS */

static result_t qmik_req(qmi_la_h qla, qmi_func_t qmi_func, void *priv,
    uint32_t priv_flags, uint32_t *priv_flags_new, qmi_error_t *qmi_error)
{
    qmi_request_t       *req = NULL;
    result_t            err;
    DECLARE_FNAME("qmik_req");

    *qmi_error = QMI_ERR_NONE;

    err = qmi_request_alloc(qla, qla->ql, &req);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: cannot allocate a request, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    req->priv = priv;
    req->priv_flags = priv_flags;

    err = qmi_func(req);
    if (err)
    {
        DBG_E(DQMI_APP, ("%s: request error, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    err = qmi_request_wait(req, QMI_REQ_TIMEOUT);

    /* UWE_PROTO is set when QMI response returns a QMI error code */
    if (err == UWE_PROTO || req->err == UWE_PROTO)
    {
        *qmi_error = req->qmi_error;
        goto Exit;
    }

    if (err)
    {
        DBG_E(DQMI_APP, ("%s: wait error, %d(%s)\n", fname, err,
            uwe_str(err)));
        goto Exit;
    }

    if (req->err)
    {
        DBG_REQ_E(req);

        err = req->err;
        goto Exit;
    }

    if (priv_flags_new)
        *priv_flags_new = req->priv_flags;

    DBG_V(DQMI_APP, ("%s: success\n", fname));

Exit:
    if (req)
        qmi_request_free(req);

    return err;
}

