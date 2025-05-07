/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */

#include <qmi_internal.h>

#ifdef CONFIG_QMI_DMS

#define qmi_dms_nodata_req(req, msg_id) qmi_svc_nodata_req(req, QMI_DMS, msg_id)
#define qmi_dms_send(req, msg_id, m) qmi_request_send(req, QMI_DMS, msg_id, m)

result_t qmi_dms_init(void)
{
    DECLARE_FNAME("qmi_dms_init");

    DBG_V(DQMI_DMS, ("%s: entered\n", fname));

    return UWE_OK;
}

void qmi_dms_uninit(void)
{
    DECLARE_FNAME("qmi_dms_uninit");

    DBG_V(DQMI_DMS, ("%s: entered\n", fname));
}

result_t qmi_dms_set_event_report(qmi_request_t *req)
{
    struct mbuf                 *m, *m_tmp;
    uint32_t                    event_bm;
    qmi_set_event_params_t      *ep;

    ep = (qmi_set_event_params_t *)req->priv;
    event_bm = ep->event_bm;

    m = j_m_gethdr(MT_DATA);
    if (!m)
        return UWE_NOMEM;

    /* Set data pointer to the end of buffer */
    M_ALIGN(m, 0);

    /* The initial length is zero. */
    m->m_pkt_len = m->m_len = 0;

    /* Power state */
    m_tmp = qmi_prepend_tlv_u8(m, TLV_DMS_SET_EVENT_REPORT_POWER_STATE,
        event_bm & QMI_EV_POWER_STATE ? 1 : 0);
    if (!m_tmp)
        goto Error;

    m = m_tmp;

    /* Battery level limits, the extra parameter of QMI_EV_POWER_STATE */
    if (event_bm & QMI_EV_POWER_STATE)
    {
        tlv_battery_lvl_report_t tlv;

        tlv.type = TLV_DMS_SET_EVENT_REPORT_BATTERY_LEVEL;
        ua_set_le16(tlv.length, sizeof(tlv) - sizeof(tlv_t));
        tlv.battery_lvl_lower_limit = ep->battery_lvl_lower_limit;
        tlv.battery_lvl_upper_limit = ep->battery_lvl_upper_limit;

        m_tmp = j_m_prepend(m, sizeof(tlv));
        if (!m_tmp)
            goto Error;

        m = m_tmp;
        j_m_copyback(m, 0, sizeof(tlv), &tlv);
    }

    /* PIN state */
    m_tmp = qmi_prepend_tlv_u8(m, TLV_DMS_SET_EVENT_REPORT_PIN_STATE,
        event_bm & QMI_EV_PIN_STATUS ? 1 : 0);
    if (!m_tmp)
        goto Error;

    m = m_tmp;

    return qmi_dms_send(req, QMI_DMS_SET_EVENT_REPORT, m);

Error:
    j_m_freem(m);
    return UWE_NOMEM;
}

static void qmi_dms_set_event_report_resp(qmi_request_t *req, struct mbuf *m)
{
    qmi_svc_nodata_resp(req, m);
}

static void qmi_dms_event_report_ind(qmi_link_t *ql, qmi_client_id_t client_id,
    struct mbuf *m)
{
    qmi_event_t         ev_power;
    qmi_event_t         ev_pin;
    uint8_t             type;
    uint8_t             type_mask = 0;
    result_t            err = UWE_PARAM;
    DECLARE_FNAME("qmi_dms_event_report_ind");

    j_memset(&ev_power, 0, sizeof(qmi_event_t));
    j_memset(&ev_pin, 0, sizeof(qmi_event_t));

    DBG_V(DQMI_DMS, ("%s: client_id %d, len %lu\n", fname, client_id, 
        j_m_length(m)));

    /* Parse the message */
    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_DMS_EVENT_REPORT_IND_POWER_STATE:
            {
                tlv_power_state_t tlv;

                TLV_COPY(m, tlv);
                ev_power.u.power_state.power_status = tlv.power_status;
                ev_power.u.power_state.battery_lvl = tlv.battery_lvl;
                ev_power.type = QMI_EV_POWER_STATE;

                DBG_V(DQMI_DMS, ("%s: power state %d %d\n", fname,
                    tlv.power_status, tlv.battery_lvl));
            }
            break;

        case TLV_DMS_EVENT_REPORT_IND_PIN_1:
        case TLV_DMS_EVENT_REPORT_IND_PIN_2:
            {
                tlv_pin_status_t tlv;
                int_t i = (type == TLV_DMS_EVENT_REPORT_IND_PIN_1 ? 0 : 1);

                TLV_COPY(m, tlv);

                ev_pin.u.pin_status.pin[i].is_set = 1;
                ev_pin.u.pin_status.pin[i].status = tlv.status;
                ev_pin.u.pin_status.pin[i].verify_retries_left =
                    tlv.verify_retries_left;
                ev_pin.u.pin_status.pin[i].unblock_retries_left =
                    tlv.unblock_retries_left;
                ev_pin.type = QMI_EV_PIN_STATUS;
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
        DBG_E(DQMI_DMS, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));
        return;
    }

    /* Dispatch the event(s) data to the relevant waiters */
    if (ev_power.type)
        qmi_svc_event_notify(ql, QMI_DMS, client_id, &ev_power);
    if (ev_pin.type)
        qmi_svc_event_notify(ql, QMI_DMS, client_id, &ev_pin);
}

result_t qmi_dms_get_device_mfr(qmi_request_t *req)
{
    return qmi_dms_nodata_req(req, QMI_DMS_GET_DEVICE_MFR);
}

result_t qmi_dms_get_device_model_id(qmi_request_t *req)
{
    return qmi_dms_nodata_req(req, QMI_DMS_GET_DEVICE_MODEL_ID);
}

result_t qmi_dms_get_device_rev_id(qmi_request_t *req)
{
    return qmi_dms_nodata_req(req, QMI_DMS_GET_DEVICE_REV_ID);
}

result_t qmi_dms_get_msisdn(qmi_request_t *req)
{
    return qmi_dms_nodata_req(req, QMI_DMS_GET_MSISDN);
}

result_t qmi_dms_get_device_hardware_rev(qmi_request_t *req)
{
    return qmi_dms_nodata_req(req, QMI_DMS_GET_DEVICE_HARDWARE_REV);
}

static void qmi_dms_get_string_resp(qmi_request_t *req, struct mbuf *m)
{
    uint16_t                    actual_length = 0;
    uint8_t                     type;
    uint8_t                     type_mask = 0;
    result_t                    err = UWE_PARAM;
    qmi_result_t                qmi_result = QMI_RESULT_SUCCESS;
    qmi_error_t                 qmi_error = QMI_ERR_NONE;
    DECLARE_FNAME("qmi_dms_get_string_resp");

    DBG_V(DQMI_DMS, ("%s: entered, req %p\n", fname, req));

    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_DMS_GET_STRING:
            err = qmi_trim_tlv_str(m, (char *)req->priv,
                (uint16_t)req->priv_flags, &actual_length);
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
        TLV_DMS_GET_STRING | TLV_RESPONSE_RESULT);

Exit:
    j_m_freem(m);

    if (err)
        DBG_E(DQMI_DMS, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));
    else
        DBG_V(DQMI_DMS, ("%s: done, length %d\n", fname, actual_length));

    qmi_request_done(req, err, qmi_result, qmi_error, req->priv, actual_length);
}

result_t qmi_dms_get_device_serial_numbers(qmi_request_t *req)
{
    return qmi_dms_nodata_req(req, QMI_DMS_GET_DEVICE_SERIAL_NUMBERS);
}

static void qmi_dms_get_device_serial_numbers_resp(qmi_request_t *req,
    struct mbuf *m)
{
    qmi_device_serial_numbers_t *sn;
    uint8_t                     type;
    uint8_t                     type_mask = 0;
    result_t                    err = UWE_PARAM;
    qmi_result_t                qmi_result = QMI_RESULT_SUCCESS;
    qmi_error_t                 qmi_error = QMI_ERR_NONE;
    DECLARE_FNAME("qmi_dms_get_device_serial_numbers_resp");

    DBG_V(DQMI_DMS, ("%s: entered, req %p\n", fname, req));

    sn = (qmi_device_serial_numbers_t *)req->priv;

    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_DMS_GET_DEVICE_SERIAL_NUMBERS_ESN:
            err = qmi_trim_tlv_str(m, (char *)sn->esn, sizeof(sn->esn), NULL);
            break;

        case TLV_DMS_GET_DEVICE_SERIAL_NUMBERS_IMEI:
            err = qmi_trim_tlv_str(m, (char *)sn->imei, sizeof(sn->imei), NULL);
            break;

        case TLV_DMS_GET_DEVICE_SERIAL_NUMBERS_MEID:
            err = qmi_trim_tlv_str(m, (char *)sn->meid, sizeof(sn->meid), NULL);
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

    err = qmi_check_mandatory_tlvs(type_mask, TLV_RESPONSE_RESULT);

Exit:
    j_m_freem(m);

    if (err)
        DBG_E(DQMI_DMS, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));
    else
        DBG_V(DQMI_DMS, ("%s: done\n", fname));

    qmi_request_done(req, err, qmi_result, qmi_error, req->priv, 0);
}

result_t qmi_dms_uim_get_pin_status(qmi_request_t *req)
{
    return qmi_dms_nodata_req(req, QMI_DMS_UIM_GET_PIN_STATUS);
}

static void qmi_dms_uim_get_pin_status_resp(qmi_request_t *req,
    struct mbuf *m)
{
    qmi_pin_status_t            *pin_status;
    tlv_pin_status_t            tlv;
    uint8_t                     type;
    uint8_t                     type_mask = 0;
    result_t                    err = UWE_PARAM;
    qmi_result_t                qmi_result = QMI_RESULT_SUCCESS;
    qmi_error_t                 qmi_error = QMI_ERR_NONE;
    DECLARE_FNAME("qmi_dms_uim_get_pin_status_resp");

    DBG_V(DQMI_DMS, ("%s: entered, req %p\n", fname, req));

    pin_status = (qmi_pin_status_t *)req->priv;

    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_DMS_UIM_GET_PIN_STATUS_PIN_1:
            TLV_COPY(m, tlv);

            pin_status->pin[0].is_set = 1;
            pin_status->pin[0].status = tlv.status;
            pin_status->pin[0].verify_retries_left = tlv.verify_retries_left;
            pin_status->pin[0].unblock_retries_left = tlv.unblock_retries_left;
            break;

        case TLV_DMS_UIM_GET_PIN_STATUS_PIN_2:
            TLV_COPY(m, tlv);

            pin_status->pin[1].is_set = 1;
            pin_status->pin[1].status = tlv.status;
            pin_status->pin[1].verify_retries_left = tlv.verify_retries_left;
            pin_status->pin[1].unblock_retries_left = tlv.unblock_retries_left;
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

    err = qmi_check_mandatory_tlvs(type_mask, TLV_RESPONSE_RESULT);

Exit:
    j_m_freem(m);

    if (err)
        DBG_E(DQMI_DMS, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));
    else
        DBG_V(DQMI_DMS, ("%s: done\n", fname));

    qmi_request_done(req, err, qmi_result, qmi_error, req->priv, 0);
}

result_t qmi_dms_uim_set_pin_protection(qmi_request_t *req)
{
    struct mbuf                 *m, *m_tmp;
    tlv_pin_protection_info_t   tlv;
    uint16_t                    tlv_length;
    uint8_t                     pin_length;
    qmi_pin_op_t                *pin_op = (qmi_pin_op_t *)req->priv;

    m = j_m_gethdr(MT_DATA);
    if (!m)
        return UWE_NOMEM;

    /* Set data pointer to the end of the buffer */
    M_ALIGN(m, 0);

    /* The initial length is zero. */
    m->m_pkt_len = m->m_len = 0;

    pin_length = (uint8_t)j_strlen((char *)pin_op->pin.pin_str);

    tlv_length = sizeof(tlv) + pin_length;

    ua_set_le16(tlv.length, tlv_length - sizeof(tlv_t));

    m_tmp = j_m_prepend(m, tlv_length);
    if (!m_tmp)
        goto Error;

    m = m_tmp;

    tlv.type = TLV_DMS_UIM_SET_PIN_PROTECTION;
    tlv.pin_id = pin_op->pin.pin_id;
    tlv.protection_setting = pin_op->op == QMI_PIN_OP_ENABLE ? 1 : 0;
    tlv.pin_length = pin_length;

    j_m_copyback(m, 0, sizeof(tlv), &tlv);
    if (pin_length)
        j_m_copyback(m, sizeof(tlv), pin_length, pin_op->pin.pin_str);

    return qmi_dms_send(req, QMI_DMS_UIM_SET_PIN_PROTECTION, m);

Error:
    j_m_freem(m);
    return UWE_NOMEM;
}

static struct mbuf *qmi_prepend_tlv_pin_value(struct mbuf *m, uint8_t tlv_type,
    qmi_pin_info_t *pin)
{
    tlv_pin_value_t     tlv;
    uint8_t             pin_length;
    uint16_t            tlv_length;

    pin_length = (uint8_t)j_strlen((char *)pin->pin_str);
    tlv_length = sizeof(tlv) + pin_length;

    ua_set_le16(tlv.length, tlv_length - sizeof(tlv_t));

    m = j_m_prepend(m, tlv_length);
    if (!m)
        return NULL;

    tlv.type = tlv_type;
    tlv.pin_id = pin->pin_id;
    tlv.pin_length = pin_length;

    j_m_copyback(m, 0, sizeof(tlv), &tlv);
    if (pin_length)
        j_m_copyback(m, sizeof(tlv), pin_length, pin->pin_str);

    return m;
}

result_t qmi_dms_uim_verify_pin(qmi_request_t *req)
{
    struct mbuf         *m, *m_tmp;
    qmi_pin_op_t        *pin_op = (qmi_pin_op_t *)req->priv;

    m = j_m_gethdr(MT_DATA);
    if (!m)
        return UWE_NOMEM;

    /* Set data pointer to the end of the buffer */
    M_ALIGN(m, 0);

    /* The initial length is zero. */
    m->m_pkt_len = m->m_len = 0;

    m_tmp = qmi_prepend_tlv_pin_value(m, TLV_DMS_UIM_VERIFY_PIN, &pin_op->pin);
    if (!m_tmp)
        goto Error;
    m = m_tmp;

    return qmi_dms_send(req, QMI_DMS_UIM_VERIFY_PIN, m);

Error:
    j_m_freem(m);
    return UWE_NOMEM;
}

result_t qmi_dms_uim_unblock_or_change(qmi_request_t *req, uint16_t msg_id,
    uint8_t tlv_type)
{
    struct mbuf         *m, *m_tmp;
    qmi_pin_op_t        *pin_op = (qmi_pin_op_t *)req->priv;
    uint8_t             new_pin_length;

    m = j_m_gethdr(MT_DATA);
    if (!m)
        return UWE_NOMEM;

    /* Set data pointer to the end of the buffer */
    M_ALIGN(m, 0);

    /* The initial length is zero. */
    m->m_pkt_len = m->m_len = 0;

    /* Add the PUK */
    m_tmp = qmi_prepend_tlv_pin_value(m, tlv_type, &pin_op->pin);
    if (!m_tmp)
        goto Error;
    m = m_tmp;

    /* Add the new pin */
    new_pin_length = (uint8_t)j_strlen((char *)pin_op->pin_new.pin_str);
    m_tmp = j_m_prepend(m, 1 + new_pin_length);
    if (!m_tmp)
        goto Error;
    m = m_tmp;

    j_m_copyback(m, 0, sizeof(new_pin_length), &new_pin_length);
    if (new_pin_length)
    {
        j_m_copyback(m, sizeof(new_pin_length), new_pin_length,
            pin_op->pin_new.pin_str);
    }

    return qmi_dms_send(req, msg_id, m);

Error:
    j_m_freem(m);
    return UWE_NOMEM;
}

result_t qmi_dms_uim_unblock_pin(qmi_request_t *req)
{
    return qmi_dms_uim_unblock_or_change(req, TLV_DMS_UIM_UNBLOCK_PIN,
        QMI_DMS_UIM_UNBLOCK_PIN);
}

result_t qmi_dms_uim_change_pin(qmi_request_t *req)
{
    return qmi_dms_uim_unblock_or_change(req, TLV_DMS_UIM_CHANGE_PIN,
        QMI_DMS_UIM_CHANGE_PIN);
}

static void qmi_dms_uim_operation_resp(qmi_request_t *req, struct mbuf *m)
{
    qmi_pin_op_t        *pin_op = (qmi_pin_op_t *)req->priv;
    uint8_t             type;
    uint8_t             type_mask = 0;
    result_t            err = UWE_PARAM;
    qmi_result_t        qmi_result = QMI_RESULT_SUCCESS;
    qmi_error_t         qmi_error = QMI_ERR_NONE;
    DECLARE_FNAME("qmi_dms_uim_operation_resp");

    DBG_V(DQMI_DMS, ("%s: entered, req %p\n", fname, req));

    pin_op->verify_retries_left = QMI_PIN_RETRIES_UNKNOWN;
    pin_op->unblock_retries_left = QMI_PIN_RETRIES_UNKNOWN;

    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_DMS_PIN_RETRIES_LEFT:
            {
                tlv_pin_retries_left_t tlv;

                TLV_COPY(m, tlv);

                pin_op->verify_retries_left = tlv.verify_retries_left;
                pin_op->unblock_retries_left = tlv.unblock_retries_left;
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

    err = qmi_check_mandatory_tlvs(type_mask, TLV_RESPONSE_RESULT);

Exit:
    j_m_freem(m);

    if (err)
        DBG_E(DQMI_DMS, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));
    else
        DBG_V(DQMI_DMS, ("%s: done\n", fname));

    qmi_request_done(req, err, qmi_result, qmi_error, req->priv, 0);
}

result_t qmi_dms_get_operating_mode(qmi_request_t *req)
{
    return qmi_dms_nodata_req(req, QMI_DMS_GET_OPERATING_MODE);
}

static void qmi_dms_get_operating_mode_resp(qmi_request_t *req,
    struct mbuf *m)
{
    tlv_operating_mode_t        tlv;
    uint8_t                     type;
    uint8_t                     type_mask = 0;
    result_t                    err = UWE_PARAM;
    qmi_result_t                qmi_result = QMI_RESULT_SUCCESS;
    qmi_error_t                 qmi_error = QMI_ERR_NONE;
    DECLARE_FNAME("qmi_dms_get_operating_mode_resp");

    DBG_V(DQMI_DMS, ("%s: entered, req %p\n", fname, req));

    while (j_m_length(m))
    {
        j_m_copydata(m, 0, sizeof(type), &type);

        switch (type)
        {
        case TLV_DMS_OPERATING_MODE:
            TLV_COPY(m, tlv);

            *(qmi_operating_mode_t *)req->priv = tlv.val;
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
        TLV_RESPONSE_RESULT | TLV_DMS_OPERATING_MODE);

Exit:
    j_m_freem(m);

    if (err)
        DBG_E(DQMI_DMS, ("%s: error, %d(%s)\n", fname, err, uwe_str(err)));
    else
        DBG_V(DQMI_DMS, ("%s: done\n", fname));

    qmi_request_done(req, err, qmi_result, qmi_error, req->priv, 0);
}

result_t qmi_dms_set_operating_mode(qmi_request_t *req)
{
    struct mbuf                 *m, *m_tmp;
    qmi_operating_mode_t        *mode = (qmi_operating_mode_t *)req->priv;

    m = j_m_gethdr(MT_DATA);
    if (!m)
        return UWE_NOMEM;

    /* Set data pointer to the end of the buffer */
    M_ALIGN(m, 0);

    /* The initial length is zero. */
    m->m_pkt_len = m->m_len = 0;

    m_tmp = qmi_prepend_tlv_u8(m, TLV_DMS_SET_OPERATING_MODE, *mode);
    if (!m_tmp)
        goto Error;

    m = m_tmp;

    return qmi_dms_send(req, QMI_DMS_SET_OPERATING_MODE, m);

Error:
    j_m_freem(m);
    return UWE_NOMEM;
}

static void qmi_dms_set_operating_mode_resp(qmi_request_t *req, struct mbuf *m)
{
    qmi_svc_nodata_resp(req, m);
}

void qmi_dms_input(qmi_link_t *ql, qmi_client_id_t client_id, uint16_t tid,
    qmi_request_t *req, struct mbuf *m)
{
    uint16_t            msg_id;
    result_t            err;
    DECLARE_FNAME("qmi_dms_input");

    UNUSED_VAR(ql);
    UNUSED_VAR(tid);

    if (client_id == QMI_CTL_CLIENT_ID)
    {
        DBG_E(DQMI_DMS, ("%s: bad client id\n", fname));
        goto Error;
    }

    err = qmi_trim_msg_header(m, &msg_id);
    if (err)
    {
        DBG_E(DQMI_DMS, ("%s: bad message header\n", fname));
        goto Error;
    }

    DBG_V(DQMI_DMS, ("%s: %s, client_id %d, tid %d, msg_id 0x%x, length %lu\n",
        fname, req ? "response" : "indication", client_id, tid, msg_id,
        j_m_length(m)));

    switch (msg_id)
    {
    case QMI_DMS_RESET:
        goto Error_unsupported;

    case QMI_DMS_SET_EVENT_REPORT:
        if (req)
            qmi_dms_set_event_report_resp(req, m);
        else
            qmi_dms_event_report_ind(ql, client_id, m);
        break;

    case QMI_DMS_GET_DEVICE_CAP:
        goto Error_unsupported;

    case QMI_DMS_GET_DEVICE_MFR:
    case QMI_DMS_GET_DEVICE_MODEL_ID:
    case QMI_DMS_GET_DEVICE_REV_ID:
    case QMI_DMS_GET_MSISDN:
        qmi_dms_get_string_resp(req, m);
        break;

    case QMI_DMS_GET_DEVICE_SERIAL_NUMBERS:
        qmi_dms_get_device_serial_numbers_resp(req, m);
        break;

    case QMI_DMS_GET_POWER_STATE:
        goto Error_unsupported;

    case QMI_DMS_UIM_SET_PIN_PROTECTION:
    case QMI_DMS_UIM_VERIFY_PIN:
    case QMI_DMS_UIM_UNBLOCK_PIN:
    case QMI_DMS_UIM_CHANGE_PIN:
        qmi_dms_uim_operation_resp(req, m);
        break;

    case QMI_DMS_UIM_GET_PIN_STATUS:
        qmi_dms_uim_get_pin_status_resp(req, m);
        break;

    case QMI_DMS_GET_DEVICE_HARDWARE_REV:
        qmi_dms_get_string_resp(req, m);
        break;

    case QMI_DMS_GET_OPERATING_MODE:
        qmi_dms_get_operating_mode_resp(req, m);
        break;

    case QMI_DMS_SET_OPERATING_MODE:
        qmi_dms_set_operating_mode_resp(req, m);
        break;

    default:
        DBG_E(DQMI_DMS, ("%s: bad msg_id 0x%x\n", fname, msg_id));
        goto Error;
    }

    /* Success */
    return;

Error_unsupported: /* TODO: this label should eventually go away */
    DBG_E(DQMI_DMS, ("%s: unsupported msg_id 0x%x, %s\n", fname, msg_id,
        req ? "response" : "indication"));

Error:
    j_m_freem(m);
}

#endif /* CONFIG_QMI_DMS */

