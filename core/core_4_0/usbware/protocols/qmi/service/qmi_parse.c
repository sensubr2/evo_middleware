/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */

#include <qmi_internal.h>

struct mbuf *qmi_prepend_tlv_str(struct mbuf *m, uint8_t tlv_type,
    const char *str)
{
    uint16_t    slen = (uint16_t)j_strlen(str);
    tlv_t       tlv;

    /* 'slen' is allowed to be 0 */

    m = j_m_prepend(m, sizeof(tlv) + slen);
    if (!m)
        return NULL;

    tlv.type = tlv_type;
    ua_set_le16(tlv.length, slen);

    j_m_copyback(m, 0, sizeof(tlv_t), &tlv);
    j_m_copyback(m, sizeof(tlv_t), slen, str);

    return m;
}

result_t qmi_trim_tlv_str(struct mbuf *m, char *val, uint16_t length,
    uint16_t *_actual_length)
{
    tlv_t       tlv;
    uint16_t    tlv_length;
    uint16_t    actual_length;
    DECLARE_FNAME("qmi_trim_tlv_str");

    if (j_m_length(m) < (int32_t)sizeof(tlv_t))
        return UWE_PARAM;

    j_m_copydata(m, 0, sizeof(tlv_t), &tlv);

    tlv_length = ua_get_le16(tlv.length);

    if (j_m_length(m) < tlv_length)
        return UWE_PARAM;

    DBG_IF(length < tlv_length)
    {
        DBG_W(DQMI_GENERAL, ("%s: truncate from %d to %d\n", fname, tlv_length,
            length));
    }

    actual_length = MIN(tlv_length, length);
    if (_actual_length)
        *_actual_length = actual_length;

    /* Copy *actual_length, this may not copy the entire TLV data. */
    j_m_copydata(m, sizeof(tlv_t), actual_length, val);

    /* Consume the entire TLV. */
    j_m_adj(m, sizeof(tlv_t) + tlv_length);

    if (length > actual_length)
        val[actual_length] = 0;
    else if (length)
        val[length - 1] = 0;

    return UWE_OK;
}

struct mbuf *qmi_prepend_tlv_u8(struct mbuf *m, uint8_t tlv_type,
    uint8_t val)
{
    tlv_u8_t tlv;

    m = j_m_prepend(m, sizeof(tlv));
    if (!m)
        return NULL;

    tlv.type = tlv_type;
    ua_set_le16(tlv.length, sizeof(val));
    tlv.val = val;

    j_m_copyback(m, 0, sizeof(tlv), &tlv);

    return m;
}

struct mbuf *qmi_prepend_tlv_u16(struct mbuf *m, uint8_t tlv_type,
    uint16_t val)
{
    tlv_u16_t tlv;

    m = j_m_prepend(m, sizeof(tlv));
    if (!m)
        return NULL;

    tlv.type = tlv_type;
    ua_set_le16(tlv.length, sizeof(val));
    ua_set_le16(tlv.val, val);

    j_m_copyback(m, 0, sizeof(tlv), &tlv);

    return m;
}

struct mbuf *qmi_prepend_tlv_u32(struct mbuf *m, uint8_t tlv_type,
    uint32_t val)
{
    tlv_u32_t tlv;

    m = j_m_prepend(m, sizeof(tlv));
    if (!m)
        return NULL;

    tlv.type = tlv_type;
    ua_set_le16(tlv.length, sizeof(val));
    ua_set_le32(tlv.val, val);

    j_m_copyback(m, 0, sizeof(tlv), &tlv);

    return m;
}

/* netaddr is a 4-byte array. It is copied without swapping the byte order */
struct mbuf *qmi_prepend_tlv_netaddr(struct mbuf *m, uint8_t tlv_type,
    uint8_t *netaddr)
{
    tlv_u32_t tlv;

    m = j_m_prepend(m, sizeof(tlv));
    if (!m)
        return NULL;

    tlv.type = tlv_type;
    ua_set_le16(tlv.length, sizeof(tlv.val));
    j_memcpy(tlv.val, netaddr, sizeof(tlv.val));

    j_m_copyback(m, 0, sizeof(tlv), &tlv);

    return m;
}

struct mbuf *qmi_prepend_tlv_umts_qos(struct mbuf *m, uint8_t tlv_type,
    umts_qos_t *umts)
{
    tlv_wds_umts_qos_t tlv;

    m = j_m_prepend(m, sizeof(tlv));
    if (!m)
        return NULL;

    tlv.type = tlv_type;
    ua_set_le16(tlv.length, sizeof(tlv) - sizeof(tlv_t));

    tlv.traffic_class = umts->traffic_class;
    ua_set_le32(tlv.max_uplink_bitrate, umts->max_uplink_bitrate);
    ua_set_le32(tlv.max_downlink_bitrate, umts->max_downlink_bitrate);
    ua_set_le32(tlv.guaranteed_uplink_bitrate, umts->guaranteed_uplink_bitrate);
    ua_set_le32(tlv.guaranteed_downlink_bitrate,
        umts->guaranteed_downlink_bitrate);
    tlv.qos_delivery_order = umts->qos_delivery_order;
    ua_set_le32(tlv.max_sdu_size, umts->max_sdu_size);
    tlv.sdu_error_ratio = umts->sdu_error_ratio;
    tlv.residual_ber_ratio = umts->residual_ber_ratio;
    tlv.delivery_erroneous_sdus = umts->delivery_erroneous_sdus;
    ua_set_le32(tlv.transfer_delay, umts->transfer_delay);
    ua_set_le32(tlv.traffic_handling_priority, umts->traffic_handling_priority);

    j_m_copyback(m, 0, sizeof(tlv), &tlv);

    return m;
}

result_t qmi_trim_tlv_umts_qos(struct mbuf *m, umts_qos_t *umts)
{
    tlv_wds_umts_qos_t tlv;

    if (j_m_length(m) < sizeof(tlv))
        return UWE_PARAM;

    j_m_copydata(m, 0, sizeof(tlv), &tlv);
    j_m_adj(m, sizeof(tlv));

    umts->traffic_class = tlv.traffic_class;
    umts->max_uplink_bitrate = ua_get_le32(tlv.max_uplink_bitrate);
    umts->max_downlink_bitrate = ua_get_le32(tlv.max_downlink_bitrate);
    umts->guaranteed_uplink_bitrate =
        ua_get_le32(tlv.guaranteed_uplink_bitrate);
    umts->guaranteed_downlink_bitrate =
        ua_get_le32(tlv.guaranteed_downlink_bitrate);
    umts->qos_delivery_order = tlv.qos_delivery_order;
    umts->max_sdu_size = ua_get_le32(tlv.max_sdu_size);
    umts->sdu_error_ratio = tlv.sdu_error_ratio;
    umts->residual_ber_ratio = tlv.residual_ber_ratio;
    umts->delivery_erroneous_sdus = tlv.delivery_erroneous_sdus;
    umts->transfer_delay = ua_get_le32(tlv.transfer_delay);
    umts->traffic_handling_priority =
        ua_get_le32(tlv.traffic_handling_priority);

    return UWE_OK;
}

struct mbuf *qmi_prepend_tlv_gprs_qos(struct mbuf *m, uint8_t tlv_type,
    gprs_qos_t *gprs)
{
    tlv_wds_gprs_qos_t tlv;

    m = j_m_prepend(m, sizeof(tlv));
    if (!m)
        return NULL;

    tlv.type = tlv_type;
    ua_set_le16(tlv.length, sizeof(tlv) - sizeof(tlv_t));

    ua_set_le32(tlv.precedence_class, gprs->precedence_class);
    ua_set_le32(tlv.delay_class, gprs->delay_class);
    ua_set_le32(tlv.reliability_class, gprs->reliability_class);
    ua_set_le32(tlv.peak_throughput_class, gprs->peak_throughput_class);
    ua_set_le32(tlv.mean_throughput_class, gprs->mean_throughput_class);

    j_m_copyback(m, 0, sizeof(tlv), &tlv);

    return m;
}

result_t qmi_trim_tlv_gprs_qos(struct mbuf *m, gprs_qos_t *gprs)
{
    tlv_wds_gprs_qos_t tlv;

    if (j_m_length(m) < sizeof(tlv))
        return UWE_PARAM;

    j_m_copydata(m, 0, sizeof(tlv), &tlv);
    j_m_adj(m, sizeof(tlv));

    gprs->precedence_class = ua_get_le32(tlv.precedence_class);
    gprs->delay_class = ua_get_le32(tlv.delay_class);
    gprs->reliability_class = ua_get_le32(tlv.reliability_class);
    gprs->peak_throughput_class = ua_get_le32(tlv.peak_throughput_class);
    gprs->mean_throughput_class = ua_get_le32(tlv.mean_throughput_class);

    return UWE_OK;
}

struct mbuf *qmi_prepend_tlv_profile_id(struct mbuf *m, uint8_t tlv_type,
    qmi_profile_identifier_t *profile_id)
{
    tlv_wds_profile_identifier_t tlv;

    m = j_m_prepend(m, sizeof(tlv));
    if (!m)
        return NULL;

    tlv.type = tlv_type;
    ua_set_le16(tlv.length, sizeof(tlv.profile_type) +
        sizeof(tlv.profile_index));
    tlv.profile_type = profile_id->profile_type;
    tlv.profile_index = profile_id->profile_index;

    j_m_copyback(m, 0, sizeof(tlv), &tlv);

    return m;
}

struct mbuf *qmi_prepend_msg_header(struct mbuf *m, uint16_t msg_id)
{
    qmi_msg_hdr_t       msg_hdr;

    ua_set_le16(msg_hdr.msg_id, msg_id);
    ua_set_le16(msg_hdr.length, (uint16_t)j_m_length(m));

    m = j_m_prepend(m, sizeof(msg_hdr));
    if (!m)
        return NULL;

    j_m_copyback(m, 0, sizeof(msg_hdr), &msg_hdr);

    return m;
}

result_t qmi_trim_msg_header(struct mbuf *m, uint16_t *msg_id)
{
    qmi_msg_hdr_t       msg_hdr;

    j_m_copydata(m, 0, sizeof(msg_hdr), &msg_hdr);

    *msg_id = ua_get_le16(msg_hdr.msg_id);

    j_m_adj(m, sizeof(msg_hdr));

    if (j_m_length(m) != ua_get_le16(msg_hdr.length))
        return UWE_PARAM;

    return UWE_OK;
}

result_t qmi_check_mandatory_tlvs(uint8_t type_mask, uint8_t mask_mandatory)
{
    DECLARE_FNAME("qmi_check_mandatory_tlvs");

    if ((type_mask & mask_mandatory) != mask_mandatory)
    {
        DBG_E(DQMI_GENERAL, ("%s: mandatory TLVs not found, mask 0x%x\n",
            fname, type_mask));
        return UWE_PARAM;
    }

    return UWE_OK;
}

