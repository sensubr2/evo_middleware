/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdivar.h>
#include <dev/usb/usbdi_util.h>
#include <dev/usb/usb_quirks.h>

#include "jrt.h"
#include "jwifi_utils.h"
#include "jwifi_bss_table.h"
#include "jwifi_stm.h"
#include "jrt_reg_access.h"
#include "jrt_adapter.h"
#include "jrt_mlme.h"
#include "jwifi_mlme_cntl.h"
#include "jwifi_mlme_sync.h"
#include "jwifi_tx.h"
#include "jwifi_tx_mgt.h"

#define MIN_CHANNEL_TIME	110
#define MAX_CHANNEL_TIME	140
#define	FAST_ACTIVE_SCAN_TIME	30
#define JOIN_TIMEOUT		5000

#define CAP_IS_ESS_ON(x)	(((x) & 0x0001) != 0)
#define CAP_IS_PRIVACY_ON(x)    (((x) & 0x0010) != 0)

static uint8_t	wpa_oui[] = {0x00, 0x50, 0xf2, 0x01};
static uint8_t	wpa2_oui[] = {0x00, 0x0f, 0xac};

typedef struct eid_s {
    uint8_t	eid;
    uint8_t	len;
    int8_t	octet[1];
} eid_t;

typedef struct local_stm {
    void	*stm;
    jrt_softc_t	*sc;
    jwifi_bss_t	bss;
    jtask_h	scan_timer;
    jtask_h	beacon_timer;
    jtask_h	join_task;
    void	*data;
} local_stm_t;

static void suspend_msdu_transmission(jrt_softc_t *sc)
{
    DBG_V(DHOST_WIFI, ("suspend_msdu_transmission: Enter (Scanning....)\n"));

    if (sc->connected)
	jrt_read_bbp_register(sc, 17, &sc->ad.bbp_tuning.r17_current_value);

    DBG_V(DHOST_WIFI, ("suspend_msdu_transmission: OK\n"));
}

static void get_bss_cipher(eid_t *eid, jwifi_bss_t *bss,
    jwifi_auth_mode_t base_auth_mode)
{
    uint8_t *p_tmp = (uint8_t *)eid;
    uint16_t count;
    
    DBG_V(DHOST_WIFI, ("get_bss_cipher: Enter\n"));

    bss->auth_mode = JWIFI_AUTH_MODE_OPEN;
    bss->cipher.pair = JWIFI_ENCRYPTION_NONE;
    bss->cipher.group = JWIFI_ENCRYPTION_NONE;
    bss->cipher.mixed = 0;
		   
    switch (base_auth_mode)
    {
    case JWIFI_AUTH_MODE_WPA:
	DBG_I(DHOST_WIFI, ("get_bss_cipher: Base auth mode ===> WPA\n"));
	p_tmp += 11;

	break;
    case JWIFI_AUTH_MODE_WPA2:
	DBG_I(DHOST_WIFI, ("get_bss_cipher: Base auth mode ===> WPA2\n"));
	p_tmp += 7;

	break;
    default:
	DBG_W(DHOST_WIFI, ("get_bss_cipher: Incorrect auth mode\n"));
	return;
    }

    switch (*p_tmp)
    {
    case 1:
    case 5:
        bss->cipher.group = JWIFI_ENCRYPTION_WEP;
	    
        DBG_I(DHOST_WIFI, ("get_bss_cipher: Group cipher = WEP\n"));

        break;
    case 2:
        bss->cipher.group = JWIFI_ENCRYPTION_TKIP;

        DBG_I(DHOST_WIFI, ("get_bss_cipher: Group cipher = TKIP\n"));

        break;
    case 4:
        bss->cipher.group = JWIFI_ENCRYPTION_AES;

        DBG_I(DHOST_WIFI, ("get_bss_cipher: Group cipher = AES\n"));

        break;
    default:
        DBG_W(DHOST_WIFI, ("get_bss_cipher: Group cipher = undefined\n"));
        break;
    }

    p_tmp++;

    j_memcpy(&count, p_tmp, sizeof(uint16_t));
    count = uw_letoh16(count);

    DBG_I(DHOST_WIFI, ("get_bss_cipher: Pair count = %d\n", count));

    p_tmp += sizeof(uint16_t);

    while (count)
    {
	jwifi_encryption_t tmp_cipher = JWIFI_ENCRYPTION_NONE;
	
	p_tmp += 3;

	switch (*p_tmp)
	{
	case 1:
	case 5:
            tmp_cipher = JWIFI_ENCRYPTION_WEP;

            DBG_I(DHOST_WIFI, ("get_bss_cipher: Pair cipher = WEP\n"));

            break;
	case 2:
            tmp_cipher = JWIFI_ENCRYPTION_TKIP;

            DBG_I(DHOST_WIFI, ("get_bss_cipher: Pair cipher = TKIP\n"));

            break;
        case 4:
            tmp_cipher = JWIFI_ENCRYPTION_AES;

            DBG_I(DHOST_WIFI, ("get_bss_cipher: Pair cipher = AES\n"));

            break;
	default:
            DBG_W(DHOST_WIFI, ("get_bss_cipher: Pair cipher = undefined\n"));

            break;
        }

	if (tmp_cipher > bss->cipher.pair)
	    bss->cipher.pair = tmp_cipher;

	p_tmp++;
	count--;
    }

    j_memcpy(&count, p_tmp, sizeof(uint16_t));
    count = uw_letoh16(count);

    DBG_I(DHOST_WIFI, ("get_bss_cipher: Auth count = %d\n", count));

    p_tmp += sizeof(uint16_t);

    while (count)
    {
	p_tmp += 3;

	switch (*p_tmp)
	{
	case 1:
	case 5:
            bss->auth_mode = base_auth_mode;

            DBG_I(DHOST_WIFI, ("get_bss_cipher: Auth = BASE\n"));

            break;
	case 2:
            bss->auth_mode = base_auth_mode + 1; /* PSK = WPA/WPA2 + 1 */

            DBG_I(DHOST_WIFI, ("get_bss_cipher: Auth = BASE + PSK\n"));

            break;
	default:
            DBG_W(DHOST_WIFI, ("get_bss_cipher: Auth = undefined\n"));

            break;
        }

	p_tmp++;
	count--;
    }
    
    DBG_V(DHOST_WIFI, ("get_bss_cipher: OK\n"));
}

static bool_t fill_bss_from_response(jrt_softc_t *sc, void *msg, 
    uint32_t msg_len, jwifi_bss_t *bss)
{
    int8_t *ptr;
    jwifi_frame_802_11_t *frame;
    eid_t *eid;
    uint8_t sanity = 0;
    uint32_t length = 0;

    j_memset(bss, 0, sizeof(jwifi_bss_t));

    bss->cipher.pair = JWIFI_ENCRYPTION_NONE;
    bss->cipher.group = JWIFI_ENCRYPTION_NONE;
    
    frame = (jwifi_frame_802_11_t *)msg;

    jwifi_mac_copy(bss->bssid, (uint8_t *)frame->hdr.addr3);

    ptr = (int8_t *)frame->octet;
    length += LENGTH_802_11;

    ptr += TIMESTAMP_LEN;
    length += TIMESTAMP_LEN;

    j_memcpy(&bss->beacon_period, ptr, 2);
    
    ptr += 2;
    length += 2;

    j_memcpy(&bss->capability_info, ptr, 2);
    
    ptr += 2;
    length += 2;

    if (CAP_IS_ESS_ON(bss->capability_info)) 
	bss->bss_type = BSS_INFRA;
    else 
	bss->bss_type = BSS_ADHOC;

    if (CAP_IS_PRIVACY_ON(bss->capability_info)) 
    {
	DBG_I(DHOST_WIFI, ("fill_bss_from_response: SECURED\n"));
	bss->is_secured = 1;
    }
    else 
    {
	bss->is_secured = 0;
    }

    eid = (eid_t *)ptr;

    while ((length + 2 + eid->len) <= msg_len) 
    {
	switch (eid->eid)
	{
	case IE_SSID:
            if (sanity & 0x1)
                break;

            if(eid->len > MAX_LEN_OF_SSID)
            {
                DBG_E(DHOST_WIFI, ("fill_bss_from_response: wrong IE_SSID "
                    "(len=%d)\n", eid->len));

                return 0;
            }

            j_memcpy(bss->ssid.ssid, eid->octet, eid->len);
            bss->ssid.len = eid->len;

            DBG_I(DHOST_WIFI, ("fill_bss_from_response: SSID '%32s'\n", 
                bss->ssid.ssid));

            sanity |= 0x1;

            break;
	case IE_SUPP_RATES:
	    {
		int_t i = 0;
		uint8_t max_rate = 0;
		uint32_t max_rate_mbps = 0;
		
		if(eid->len > MAX_LEN_OF_SUPPORTED_RATES)
		{
		    DBG_E(DHOST_WIFI, ("fill_bss_from_response: wrong "
                        "IE_SUPP_RATES (len=%d)\n", eid->len));

		    return 0;
		}

		j_memcpy(bss->sup_rate, eid->octet, eid->len);
		bss->sup_rate_len = eid->len;

		sanity |= 0x2;

		for (i = 0; i < eid->len; i++)
		{
		    uint8_t rate = bss->sup_rate[i] & 0x7f;
		    
		    if (rate > max_rate)
			max_rate = rate;
		}

		max_rate_mbps = (max_rate / 2) * 1000000;

		if (max_rate_mbps > bss->max_rate_mbps)
		    bss->max_rate_mbps = max_rate_mbps;
		
		break;
	    }
	case IE_EXT_SUPP_RATES:
	    {
		int_t i = 0;
		uint8_t max_rate = 0;
		uint32_t max_rate_mbps = 0;
		
		if (eid->len <= MAX_LEN_OF_SUPPORTED_RATES)
		{
		    j_memcpy(&bss->ext_rate, eid->octet, eid->len);
		    bss->ext_rate_len = eid->len;
		}
		
		for (i = 0; i < eid->len; i++)
		{
		    uint8_t rate = bss->ext_rate[i] & 0x7f;
		    
		    if (rate > max_rate)
			max_rate = rate;
		}
	
		max_rate_mbps = (max_rate / 2) * 1000000;

		if (max_rate_mbps > bss->max_rate_mbps)
		    bss->max_rate_mbps = max_rate_mbps;
		
		break;
	    }
	case IE_FH_PARM:
            DBG_W(DHOST_WIFI, ("fill_bss_from_response: IE_FH_PARM\n"));

            break;
	case IE_DS_PARM:
            if(eid->len != 1)
            {
                DBG_E(DHOST_WIFI, ("fill_bss_from_response: wrong IE_DS_PARM "
                    "(len=%d)\n", eid->len));
                return 0;
            }

            bss->channel = *eid->octet;

            sanity |= 0x4;

            break;
        case IE_CF_PARM:
            {
                uint8_t *octet = (uint8_t *)eid->octet;

                if(eid->len != 6)
                {
                    DBG_E(DHOST_WIFI, ("fill_bss_from_response: "
			"wrong IE_CF_PARM (len=%d)\n", eid->len));

		    return 0;
		}

		bss->cfp_count = octet[0];
		bss->cfp_period = octet[1];
		bss->cfp_max_duration = octet[2] + 256 * octet[3];
		bss->cfp_dur_remaining = octet[4] + 256 * octet[5];

		break;
	    }
	case IE_IBSS_PARM:
            if(eid->len != 2)
            {
                DBG_E(DHOST_WIFI, ("fill_bss_from_response: wrong IE_IBSS_PARM "
                    "(len=%d)\n", eid->len));

                return 0;
            }

            j_memcpy(&bss->atim_win, eid->octet, eid->len);

            break;
        case IE_VENDOR_SPECIFIC:
            if (!j_memcmp(eid->octet, wpa_oui, 4))
                get_bss_cipher(eid, bss, JWIFI_AUTH_MODE_WPA);
            break;
	case IE_RSN:
	    {
		uint16_t rsn_version;

		j_memcpy(&rsn_version, eid->octet, sizeof(uint16_t));

		rsn_version = uw_letoh16(rsn_version);

		DBG_I(DHOST_WIFI, ("fill_bss_from_response: RSN (WPA2) "
		    "(len=%d) version=%d\n", eid->len, rsn_version));

		if (rsn_version != 1)
		    break;

		if (j_memcmp(eid->octet + 2, wpa2_oui, 3))
		    break;

                get_bss_cipher(eid, bss, JWIFI_AUTH_MODE_WPA2);

		break;
	    }
	default:
            DBG_W(DHOST_WIFI, ("fill_bss_from_response: unrecognized EID %d "
                "(len=%d)\n", eid->eid, eid->len));
            break;
        }

	length = length + 2 + eid->len;
	eid = (eid_t *)((uint8_t *)eid + 2 + eid->len); 	   
    }

    if ((sc->ad.latch_rf_regs.channel > 14) && ((sanity & 0x04) == 0))
    {
	bss->channel = sc->ad.latch_rf_regs.channel;
	sanity |= 0x4;		
    }

    if (sanity != 0x7)
    {
	DBG_E(DHOST_WIFI, ("fill_bss_from_response: missing field, "
            "Sanity=0x%02x\n", sanity));

	return 0;
    }

    if ((!bss->ssid.len) || (jwifi_ssid_equal(&bss->ssid, NULL)))
	bss->hidden = 1;

    if (bss->is_secured)
    {
	if (bss->auth_mode == JWIFI_AUTH_MODE_OPEN)
	{
	    bss->auth_mode = JWIFI_AUTH_MODE_SHARED;

	    DBG_I(DHOST_WIFI, ("fill_bss_from_response: Auth = WEP "
                "(shared)\n"));
	}
    }
    
    return 1;
}

static bool_t scan_req_sanity(jrt_softc_t *sc, void *msg, uint32_t msg_len,
    uint8_t *bss_type, uint8_t *ssid, uint8_t *ssid_len, uint8_t *scan_type)
{
    jrt_mlme_scan_req_t *info;

    info = (jrt_mlme_scan_req_t *)(msg);

    *bss_type = info->bss_type;
    *ssid_len = info->ssid_len;

    j_memcpy(ssid, info->ssid, *ssid_len);

    *scan_type = info->scan_type;

    if ((*bss_type == BSS_INFRA) || (*bss_type == BSS_ADHOC) ||
	(*bss_type == BSS_ANY))
    {
	if ((*scan_type == SCAN_ACTIVE) || (*scan_type == FAST_SCAN_ACTIVE) ||
	    (*scan_type == SCAN_PASSIVE))
	{
	    return 1;
	}
    }

    DBG_E(DHOST_WIFI, ("scan_req_sanity: fail - wrong bss_type or "
        "scan_type\n"));

    return 0;
}

static void scan_timeout(void *data)
{
    jrt_softc_t *sc = (jrt_softc_t *)data;
    
    DBG_V(DHOST_WIFI, ("scan_timeout: Enter\n"));
    
    if ((!sc->dev_attached) || (!sc->dev_up))
	return;

    jwifi_mlme_enqueue(sc->mlme, SYNC_STATE_MACHINE, MT2_SCAN_TIMEOUT, 0, NULL);
    
    DBG_V(DHOST_WIFI, ("scan_timeout: OK\n"));
}

static void beacon_timeout(void *data)
{
    jrt_softc_t *sc = (jrt_softc_t *)data;
    
    DBG_V(DHOST_WIFI, ("beacon_timeout: Enter\n"));
    
    if ((!sc->dev_attached) || (!sc->dev_up))
	return;

    jwifi_mlme_enqueue(sc->mlme, SYNC_STATE_MACHINE, MT2_BEACON_TIMEOUT, 0, 
        NULL);
    
    DBG_V(DHOST_WIFI, ("beacon_timeout: OK\n"));
}

static uint8_t next_channel(jrt_softc_t *sc, uint8_t channel)
{
    int_t i = 0;
    uint8_t next_channel = 0;

    for (i = 0; i < (sc->ad.channel_list_num - 1); i ++)
    {
	if (channel == sc->ad.channel_list[i].channel)
	{
	    next_channel = sc->ad.channel_list[i + 1].channel;
	    break;
	}
    }

    return next_channel;
}

static void sync_default_func(void *adapter, void *data)
{
}

static uint8_t BROADCAST_ADDR[MAC_ADDR_LEN] = {
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff};

static uint8_t ssid_ie		= IE_SSID;
static uint8_t sup_rate_ie	= IE_SUPP_RATES;
static uint8_t ext_rate_ie	= IE_EXT_SUPP_RATES;

static void scan_next_channel(local_stm_t *stm)
{
    jrt_softc_t *sc = stm->sc;
    jwifi_header_802_11_t hdr80211;
    uint8_t *out_buff = NULL;
    uint32_t frame_len = 0;
    uint8_t ssid_len = 0;
    uint8_t scan_type = sc->connect.scan_type;
    uint16_t status;
    uint8_t *sup_rate = NULL;
    uint8_t sup_rate_len;
    uint8_t *ext_rate = NULL;
    uint8_t ext_rate_len;
    uint8_t a_sup_rate[] = {0x8C, 0x12, 0x98, 0x24, 0xb0, 0x48, 0x60, 0x6C};
    uint8_t a_sup_rate_len = sizeof(a_sup_rate)/sizeof(uint8_t);
    
    DBG_V(DHOST_WIFI, ("scan_next_channel: Enter (channel = %d)\n",
	sc->connect.channel));

    if ((!sc->dev_attached) || (!sc->dev_up))
    {
	jwifi_stm_set_state(stm->stm, SYNC_IDLE);
	status = MLME_FAIL_NO_RESOURCE;

	jwifi_mlme_enqueue(sc->mlme, MLME_CNTL_STATE_MACHINE, MT2_SCAN_CONF, 2,
            &status);

	DBG_W(DHOST_WIFI, ("scan_next_channel: Adapter not exists\n"));

	return;
    }

    if (sc->connect.channel == 0) 
    {
	DBG_I(DHOST_WIFI, ("scan_next_channel: " "End of SCAN, restore to "
            "channel %d\n", sc->link.channel));

	jwifi_asic_switch_channel(sc, sc->link.channel);

	if (sc->link.channel <= 14)
	    jrt_write_bbp_register(sc, BBP_R62, 0x02);
	else
	    jrt_write_bbp_register(sc, BBP_R62, 0x04);

	sc->scanning = 0;

	jwifi_stm_set_state(stm->stm, SYNC_IDLE);
	status = MLME_SUCCESS;
	
	jwifi_mlme_enqueue(sc->mlme, MLME_CNTL_STATE_MACHINE, MT2_SCAN_CONF, 2,
            &status);

	return;
    }
    
    jwifi_asic_switch_channel(sc, sc->connect.channel);

    if (sc->connect.channel <= 14)
    {       
	jrt_write_bbp_register(sc, BBP_R62, 0x04);
	jrt_write_bbp_register(sc, 17, sc->ad.bbp_tuning.r17_lower_bound_g);
    }      
    else
    {
	jrt_write_bbp_register(sc, 17, sc->ad.bbp_tuning.r17_lower_bound_a);
	jrt_write_bbp_register(sc, BBP_R62, 0x04);
    }

    if (scan_type == FAST_SCAN_ACTIVE)
    {
	jtask_schedule(stm->scan_timer, FAST_ACTIVE_SCAN_TIME, scan_timeout, 
            (void *)sc);
    }
    else
    {
	if (sc->ad.port_cfg.phy_mode == PHY_11ABG_MIXED)
	{
	    jtask_schedule(stm->scan_timer, MIN_CHANNEL_TIME, scan_timeout, 
                (void *)sc);
	}
	else
	{
	    jtask_schedule(stm->scan_timer, MAX_CHANNEL_TIME, scan_timeout, 
                (void *)sc);
	}
    }

    if ((sc->connect.channel == 34) || (sc->connect.channel == 38) || 
	(sc->connect.channel == 42) || (sc->connect.channel == 46))
    {
	scan_type = SCAN_PASSIVE;
    }

    if ((scan_type == SCAN_ACTIVE) || (scan_type == FAST_SCAN_ACTIVE))
    {
	out_buff = (uint8_t *)jmalloc(MAX_LEN_OF_MLME_BUFFER, M_ZERO);
	if (!out_buff)
	{
	    DBG_E(DHOST_WIFI, ("scan_next_channel: Allocate memory fail\n"));

	    jwifi_stm_set_state(stm->stm, SYNC_IDLE);

	    status = MLME_FAIL_NO_RESOURCE;
	    
	    jwifi_mlme_enqueue(sc->mlme, MLME_CNTL_STATE_MACHINE, MT2_SCAN_CONF,
                2, &status);
	    
	    return;
	}

	ssid_len = sc->connect.ssid.len;

	if (sc->connect.channel <= 14)
	{
	    sup_rate = sc->ad.port_cfg.sup_rate;
	    sup_rate_len = sc->ad.port_cfg.sup_rate_len;
	    ext_rate = sc->ad.port_cfg.ext_rate;
	    ext_rate_len = sc->ad.port_cfg.ext_rate_len;
	}
	else
	{
	    sup_rate = a_sup_rate;
	    sup_rate_len = a_sup_rate_len;
	    ext_rate_len = 0;				
	}

	jwifi_tx_mgt_mac_header_init(sc, SUBTYPE_PROBE_REQ, 0, BROADCAST_ADDR, 
            BROADCAST_ADDR, &hdr80211);

	jwifi_tx_mgt_make_frame(out_buff, &frame_len, &hdr80211, 
            sizeof(jwifi_header_802_11_t));

	jwifi_tx_mgt_make_frame(out_buff, &frame_len, &ssid_ie, 1);
	jwifi_tx_mgt_make_frame(out_buff, &frame_len, &ssid_len, 1);
	jwifi_tx_mgt_make_frame(out_buff, &frame_len,
	    sc->connect.ssid.ssid, ssid_len);
	
	jwifi_tx_mgt_make_frame(out_buff, &frame_len, &sup_rate_ie, 1);
	jwifi_tx_mgt_make_frame(out_buff, &frame_len, &sup_rate_len, 1);
	jwifi_tx_mgt_make_frame(out_buff, &frame_len, sup_rate, sup_rate_len);

	if (ext_rate_len)
	{
	    jwifi_tx_mgt_make_frame(out_buff, &frame_len, &ext_rate_ie, 1);
	    jwifi_tx_mgt_make_frame(out_buff, &frame_len, &ext_rate_len, 1);
	    jwifi_tx_mgt_make_frame(out_buff, &frame_len, ext_rate, 
                ext_rate_len);
	}

	jwifi_tx_mgt_send(sc, out_buff, frame_len);

	DBG_I(DHOST_WIFI, ("scan_next_channel: Send ProbeReq @ channel=%d, "
            "Len=%d\n", sc->connect.channel, frame_len));
    }

    jwifi_stm_set_state(stm->stm, SCAN_LISTEN);

    DBG_V(DHOST_WIFI, ("scan_next_channel: OK\n"));
}

static void scan_req_action(void *stm_h, void *data)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    jwifi_ssid_t ssid;
    uint8_t scan_type;
    uint8_t bss_type;

    DBG_V(DHOST_WIFI, ("scan_req_action: Enter\n"));

    suspend_msdu_transmission(sc);

    if (scan_req_sanity(sc, elem->msg, elem->msg_len, &bss_type, ssid.ssid, 
        &ssid.len, &scan_type)== 0)
    {
	uint16_t status;
	
	DBG_E(DHOST_WIFI, ("scan_req_action: Sanity check fail. BUG!!!\n"));

	jwifi_stm_set_state(stm->stm, SYNC_IDLE);

	status = MLME_INVALID_FORMAT;
	
	jwifi_mlme_enqueue(sc->mlme, MLME_CNTL_STATE_MACHINE, MT2_SCAN_CONF, 2,
            &status);

	return;
    }

    sc->scanning = 1;

    jtask_stop(stm->scan_timer);
    jtask_stop(stm->beacon_timer);

    sc->connect.bss_type = bss_type;
    sc->connect.scan_type = scan_type;
    
    jwifi_ssid_copy(&sc->connect.ssid, &ssid);

    sc->connect.channel = sc->ad.channel_list[0].channel;
    
    scan_next_channel(stm);

    DBG_V(DHOST_WIFI, ("scan_req_action: OK\n"));
}

static void join_req_action(void *stm_h, void *data)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    jwifi_mlme_join_req_t req;
   
    DBG_V(DHOST_WIFI, ("join_req_action: Enter\n"));

    j_memcpy(&req, elem->msg, sizeof(jwifi_mlme_join_req_t));

    jtask_stop(stm->scan_timer);
    jtask_stop(stm->beacon_timer);

    jwifi_mac_copy(sc->connect.bssid, req.bss.bssid);
    jwifi_ssid_copy(&sc->connect.ssid, &req.bss.ssid);
    sc->connect.channel = req.bss.channel;

    jwifi_asic_switch_channel(sc, sc->connect.channel);

    jtask_schedule(stm->beacon_timer, JOIN_TIMEOUT, beacon_timeout, (void *)sc);

    jwifi_stm_set_state(stm->stm, JOIN_WAIT_BEACON);
    
    DBG_I(DHOST_WIFI, ("join_req_action: Switch to channel %d, SSID %s\n",
	sc->connect.channel, sc->connect.ssid.ssid));
    
    DBG_I(DHOST_WIFI, ("join_req_action: Wait BEACON from "
        "%02x:%02x:%02x:%02x:%02x:%02x ...\n", sc->connect.bssid[0],
	sc->connect.bssid[1], sc->connect.bssid[2], sc->connect.bssid[3], 
        sc->connect.bssid[4], sc->connect.bssid[5]));

    DBG_V(DHOST_WIFI, ("join_req_action: OK\n"));
}

static void invalid_state_when_scan(void *stm_h, void *data)
{
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    uint16_t status;
    
    DBG_V(DHOST_WIFI, ("invalid_state_when_scan: Enter\n"));

    sc->scanning = 0;

    jwifi_mlme_sync_reset(stm_h);

    status = MLME_STATE_MACHINE_REJECT;

    jwifi_mlme_enqueue(sc->mlme, MLME_CNTL_STATE_MACHINE, MT2_SCAN_CONF, 2,
        &status);

    DBG_V(DHOST_WIFI, ("invalid_state_when_scan: OK\n"));
}

static void peer_beacon_at_scan_action(void *stm_h, void *data)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    jwifi_bss_t bss;

    DBG_V(DHOST_WIFI, ("peer_beacon_at_scan_action: Enter\n"));

    if (!fill_bss_from_response(sc, elem->msg, elem->msg_len, &bss))
    {
	DBG_E(DHOST_WIFI, ("peer_beacon_at_scan_action: Sanity check fail, "
            "ignored\n"));

	return;
    }

    if ((elem->channel != bss.channel) || (bss.bss_type != BSS_INFRA))
	return;

    bss.rssi = jwifi_adapter_calc_rssi(sc, elem->rssi);

    DBG_I(DHOST_WIFI, ("'%32s': rssi = %d\n", bss.ssid.ssid, bss.rssi));

    jwifi_bss_table_set_bss(&sc->scan_table, &bss);
    
    DBG_V(DHOST_WIFI, ("peer_beacon_at_scan_action: OK\n"));
}

static void join_task(void *stm_h)
{
    local_stm_t *stm = (local_stm_t *)stm_h;
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)stm->data;
    jrt_softc_t *sc = stm->sc;
    uint16_t status;
    uint8_t rssi;

    DBG_V(DHOST_WIFI, ("join_task: Enter\n"));

    rssi = jwifi_adapter_calc_rssi(sc, elem->rssi);
    jwifi_adapter_bbp_tuning(sc, rssi);

    if (!sc->connect.ssid.len)
	jwifi_ssid_copy(&sc->connect.ssid, &stm->bss.ssid);

    sc->connect.capability_info = stm->bss.capability_info;
    sc->connect.bss_type = stm->bss.bss_type;
    sc->connect.beacon_period = stm->bss.beacon_period;
    sc->connect.channel = stm->bss.channel;
    sc->connect.cfp_period = stm->bss.cfp_period;
    sc->connect.cfp_max_duration = stm->bss.cfp_max_duration;
    sc->connect.sup_rate_len = stm->bss.sup_rate_len;
    j_memcpy(sc->connect.sup_rate, stm->bss.sup_rate, stm->bss.sup_rate_len);
    sc->connect.ext_rate_len = stm->bss.ext_rate_len;
    j_memcpy(sc->connect.ext_rate, stm->bss.ext_rate, stm->bss.ext_rate_len);
    
    sc->ad.port_cfg.tx_power_percentage = sc->ad.port_cfg.tx_power_default;

    jwifi_stm_set_state(stm->stm, SYNC_IDLE);

    status = MLME_SUCCESS;

    jwifi_mlme_enqueue(sc->mlme, MLME_CNTL_STATE_MACHINE, MT2_JOIN_CONF, 2,
        &status);

    DBG_I(DHOST_WIFI, ("join_task: SupRateLen=%d, ExtRateLen=%d\n",
	sc->connect.sup_rate_len, sc->connect.ext_rate_len));
    
    DBG_V(DHOST_WIFI, ("join_task: OK\n"));
}

static void peer_beacon_at_join_action(void *stm_h, void *data)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;

    DBG_V(DHOST_WIFI, ("peer_beacon_at_join_action: Enter\n"));

    if (!fill_bss_from_response(sc, elem->msg, elem->msg_len, &stm->bss))
    {
	DBG_E(DHOST_WIFI, ("peer_beacon_at_join_action: Sanity check fail, "
            "ignored\n"));

	return;
    }

    if (!jwifi_mac_equal(sc->connect.bssid, stm->bss.bssid))
    {
	DBG_W(DHOST_WIFI, ("peer_beacon_at_join_action: Other beacon, "
            "ignored\n"));

	return;
    }
	
    jtask_stop(stm->beacon_timer);

    stm->data = data;
    jtask_schedule(stm->join_task, 0, join_task, (void *)stm);
    
    DBG_V(DHOST_WIFI, ("peer_beacon_at_join_action: OK\n"));
}

static void scan_timeout_action(void *stm_h, void *data)
{
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;

    DBG_V(DHOST_WIFI, ("scan_timeout_action: Enter\n"));
    
    sc->connect.channel = next_channel(sc, sc->connect.channel);
    
    scan_next_channel(stm);
    
    DBG_V(DHOST_WIFI, ("scan_timeout_action: OK\n"));
}

result_t jwifi_mlme_sync_init(jrt_softc_t *sc, void **stm_handler)
{
    result_t rc = UWE_OK;
    local_stm_t *stm;
    
    DBG_V(DHOST_WIFI, ("jwifi_mlme_sync_init: Enter\n"));

    *stm_handler = NULL;
    
    stm = (local_stm_t *)jmalloc(sizeof(local_stm_t), M_ZERO);
    if (!stm)
    {
	rc = UWE_NOMEM;
	goto Error;
    }

    rc = jwifi_stm_init(MAX_SYNC_STATE, MAX_SYNC_MSG, SYNC_IDLE,
	sync_default_func, (void *)stm, (void **)&stm->stm);

    if (rc)
	goto Error;

    /* Column 1 */
    jwifi_stm_set_action(stm->stm, SYNC_IDLE, MT2_MLME_SCAN_REQ, 
        scan_req_action);
    jwifi_stm_set_action(stm->stm, SYNC_IDLE, MT2_MLME_JOIN_REQ, 
        join_req_action);

    /* Column 2 */
    jwifi_stm_set_action(stm->stm, JOIN_WAIT_BEACON, MT2_MLME_SCAN_REQ, 
        invalid_state_when_scan);
    jwifi_stm_set_action(stm->stm, JOIN_WAIT_BEACON, MT2_PEER_BEACON, 
        peer_beacon_at_join_action);

    /* Column 3 */
    jwifi_stm_set_action(stm->stm, SCAN_LISTEN, MT2_MLME_SCAN_REQ, 
        invalid_state_when_scan);
    jwifi_stm_set_action(stm->stm, SCAN_LISTEN, MT2_PEER_BEACON, 
        peer_beacon_at_scan_action);
    jwifi_stm_set_action(stm->stm, SCAN_LISTEN, MT2_SCAN_TIMEOUT, 
        scan_timeout_action);

    /* Timers */
    jtask_init(&stm->scan_timer, TASK_CLASS_DRIVER);
    jtask_init(&stm->beacon_timer, TASK_CLASS_DRIVER);
    jtask_init(&stm->join_task, TASK_CLASS_DRIVER);

    stm->sc = (void *)sc;

    *stm_handler = (void *)stm;
    
    DBG_V(DHOST_WIFI, ("jwifi_mlme_sync_init: OK\n"));

    return UWE_OK;

Error:
    
    DBG_E(DHOST_WIFI, ("jwifi_mlme_sync_init: Error - %d\n", rc));

    return rc;
}

void jwifi_mlme_sync_uninit(void *stm_handler)
{
    local_stm_t *stm = (local_stm_t *)stm_handler;
    
    DBG_V(DHOST_WIFI, ("jwifi_mlme_sync_uninit: Enter\n"));

    if (!stm)
	return;

    jwifi_mlme_sync_reset((void *)stm);

    if (stm->scan_timer)
    {
	jtask_uninit(stm->scan_timer);
	stm->scan_timer = NULL;
    }

    if (stm->beacon_timer)
    {
	jtask_uninit(stm->beacon_timer);
	stm->beacon_timer = NULL;
    }

    if (stm->join_task)
    {
	jtask_uninit(stm->join_task);
	stm->join_task = NULL;
    }
    
    if (stm->stm)
    {
	jwifi_stm_uninit(stm->stm);
	stm->stm = NULL;
    }

    jfree(stm);

    DBG_V(DHOST_WIFI, ("jwifi_mlme_sync_uninit: OK\n"));
}

void *jwifi_mlme_sync_get_stm(void *stm_handler)
{
    local_stm_t *stm = (local_stm_t *)stm_handler;
    
    return stm->stm;
}

void jwifi_mlme_sync_reset(void *stm_handler)
{
    local_stm_t *stm = (local_stm_t *)stm_handler;
    
    jtask_stop(stm->scan_timer);
    jtask_stop(stm->beacon_timer);
    jtask_stop(stm->join_task);

    jwifi_stm_reset(stm->stm);
}

