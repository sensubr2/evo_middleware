/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>

#include "jrt.h"
#include "jwifi_utils.h"
#include "jwifi_bss_table.h"
#include "jwifi_stm.h"
#include "jrt_adapter.h"
#include "jrt_reg_access.h"
#include "jrt_usb.h"
#include "jwifi_arcfour.h"
#include "jwifi_wpa.h"
#include "jwifi_wep.h"
#include "jrt_mlme.h"
#include "jwifi_mlme_sync.h"
#include "jwifi_mlme_auth.h"
#include "jwifi_mlme_assoc.h"
#include "jwifi_mlme_if.h"
#include "jwifi_mlme_wpa.h"
#include "jwifi_mlme_cntl.h"

typedef struct local_stm {
    void	*stm;
    jrt_softc_t	*sc;
} local_stm_t;

static void link_up(jrt_softc_t *sc)
{
    DBG_V(DHOST_WIFI, ("link_up: Enter\n"));
   
    jwifi_ssid_copy(&sc->link.ssid, &sc->connect.ssid);
    jwifi_mac_copy(sc->link.bssid, sc->connect.bssid);
    
    sc->link.channel = sc->connect.channel;
    
    sc->link.aid = sc->connect.aid;
    sc->link.capability_info = sc->connect.capability_info;
    sc->link.beacon_period = sc->connect.beacon_period;
    sc->link.cfp_max_duration = sc->connect.cfp_max_duration;
    sc->link.cfp_period = sc->connect.cfp_period;
    
    sc->link.sup_rate_len = sc->connect.sup_rate_len;
    j_memcpy(sc->link.sup_rate, sc->connect.sup_rate, sc->link.sup_rate_len);
    sc->link.ext_rate_len = sc->connect.ext_rate_len;
    j_memcpy(sc->link.ext_rate, sc->connect.ext_rate, sc->link.ext_rate_len);

    sc->link.is_secured = sc->connect.bss.is_secured;
    sc->link.auth_mode = sc->connect.bss.auth_mode;

    sc->link.max_rate_mbps = sc->connect.bss.max_rate_mbps;
    sc->link.rssi = sc->connect.bss.rssi;

    sc->connected = 1;

    jwifi_asic_set_bssid(sc, sc->link.bssid);
    jwifi_asic_set_slot_time(sc, sc->ad.port_cfg.use_short_slot_time);

    jwifi_asic_enable_bss_sync(sc);

    jwifi_set_led(sc, LED_LINK_UP);

    jwifi_mac_clear(sc->connect.bssid);
    jwifi_ssid_clear(&sc->connect.ssid);

    sc->connect.in_progress = 0;

    DBG_V(DHOST_WIFI, ("link_up: OK\n"));
}

static void link_down(jrt_softc_t *sc)
{
    DBG_V(DHOST_WIFI, ("link_down: Enter\n"));

    sc->connected = 0; 
    JRT_OPSTATUS_CLEAR_FLAG(sc, JRT_F_OP_STATUS_SHORT_SLOT_INUSED);

    jrt_usb_reg_write_4(sc, MAC_CSR9, 0x0704a414);

    jwifi_asic_set_slot_time(sc, sc->ad.port_cfg.use_short_slot_time);
    jwifi_set_led(sc, LED_LINK_DOWN);
    jwifi_asic_disable_bss_sync(sc);

    jwifi_mac_clear(sc->link.bssid);
    jwifi_ssid_clear(&sc->link.ssid);

    sc->ad.port_cfg.mlme_rate = sc->ad.port_cfg.basic_mlme_rate;
    sc->ad.port_cfg.rts_rate = sc->ad.port_cfg.basic_mlme_rate;

    if (sc->connect.channel <= 14)
	jrt_write_bbp_register(sc, 17, sc->ad.bbp_tuning.r17_lower_bound_g);
    else
	jrt_write_bbp_register(sc, 17, sc->ad.bbp_tuning.r17_lower_bound_a);
   
    switch (sc->sec_ctx.auth_mode)
    {
    case JWIFI_AUTH_MODE_OPEN:
        DBG_I(DHOST_WIFI, ("link_down: Auth mode >> OPEN\n"));
        break;
    case JWIFI_AUTH_MODE_SHARED:
	{
	    jwifi_wep_t *wep = (jwifi_wep_t *)sc->wep;
	    
	    DBG_I(DHOST_WIFI, ("link_down: Auth mode >> SHARED (WEP)\n"));

	    jwifi_wep_stop(wep);

	    break;
	}
    case JWIFI_AUTH_MODE_WPA_PSK:
    case JWIFI_AUTH_MODE_WPA2_PSK:
	DBG_I(DHOST_WIFI, ("link_down: Auth mode >> WPA/WPA2 PSK\n"));

	jwifi_mlme_enqueue(sc->mlme, WPA_STATE_MACHINE, STM_WPA_MSG_STOP,
	    0, NULL);

	break;
    default:
        DBG_W(DHOST_WIFI, ("link_down: Unsupported authentification mode\n"));
        return;
    }
    
    DBG_V(DHOST_WIFI, ("link_down: OK\n"));
}

static void bss_join(jrt_softc_t *sc, jwifi_bss_t *bss)
{
    jwifi_mlme_join_req_t join_req;

    DBG_V(DHOST_WIFI, ("bss_join: Enter\n"));

    DBG_I(DHOST_WIFI, ("bss_join: BSSID: %02x:%02x:%02X:%02x:%02x:%02X\n",
	bss->bssid[0], bss->bssid[1], bss->bssid[2], bss->bssid[3], 
        bss->bssid[4], bss->bssid[5]));

    sc->connect.in_progress = 1;

    jwifi_mac_copy(sc->connect.bssid, bss->bssid);
    sc->connect.bss_type = bss->bss_type;

    j_memcpy(&sc->connect.bss, bss, sizeof(jwifi_bss_t));
    jwifi_ssid_copy(&sc->connect.ssid, &bss->ssid);
    jwifi_ssid_copy(&sc->connect.auto_reconnect_ssid, &bss->ssid);

    sc->sec_ctx.pair_cipher = sc->connect.bss.cipher.pair;
    sc->sec_ctx.group_cipher = sc->connect.bss.cipher.group;
    sc->sec_ctx.auth_mode = sc->connect.bss.auth_mode; 

    switch (sc->sec_ctx.auth_mode)
    {
    case JWIFI_AUTH_MODE_OPEN:
        DBG_I(DHOST_WIFI, ("bss_join: Auth mode >> OPEN\n"));
        break;
    case JWIFI_AUTH_MODE_SHARED:
        DBG_I(DHOST_WIFI, ("bss_join: Auth mode >> SHARED (WEP)\n"));
        sc->connect.alg = JWIFI_AUTH_MODE_SHARED;
        break;
    case JWIFI_AUTH_MODE_WPA_PSK:
    case JWIFI_AUTH_MODE_WPA2_PSK:
        DBG_I(DHOST_WIFI, ("bss_join: Auth mode >> WPA/WPA2 PSK\n"));

	jwifi_mlme_enqueue(sc->mlme, WPA_STATE_MACHINE, STM_WPA_MSG_START,
	    0, NULL);

	break;
    default:
	DBG_E(DHOST_WIFI, ("bss_join: Unsupported authentification mode\n"));
	jwifi_mlme_stm_set_state(sc->mlme, MLME_CNTL_STATE_MACHINE, CNTL_IDLE);
	return;
    }
    
    j_memcpy(&join_req.bss, bss, sizeof(jwifi_bss_t));

    jwifi_mlme_enqueue(sc->mlme, SYNC_STATE_MACHINE, MT2_MLME_JOIN_REQ, 
	sizeof(jwifi_mlme_join_req_t), &join_req);

    jwifi_mlme_stm_set_state(sc->mlme, MLME_CNTL_STATE_MACHINE, CNTL_WAIT_JOIN);

    DBG_V(DHOST_WIFI, ("bss_join: OK\n"));
}

static void cmd_bss_list_scan(jrt_softc_t *sc, jwifi_mlme_queue_elem_t *elem)
{
    jwifi_bss_t curr_bss;
    jwifi_bss_t *found_bss = NULL;
    jrt_mlme_scan_req_t scan_req;

    DBG_V(DHOST_WIFI, ("cmd_bss_list_scan: Enter\n"));

    if (sc->connected)
    {
	found_bss = jwifi_bss_table_get_by_bssid_ssid(&sc->scan_table,
	    sc->link.bssid, &sc->link.ssid, sc->link.channel);

	if (found_bss)
	    j_memcpy(&curr_bss, found_bss, sizeof(jwifi_bss_t));
    }

    jwifi_bss_table_clear(&sc->scan_table); 

    if (found_bss)
	jwifi_bss_table_set_bss(&sc->scan_table, &curr_bss);

    j_memset(&scan_req, 0, sizeof(scan_req));

    scan_req.bss_type = BSS_ANY;
    scan_req.scan_type = SCAN_PASSIVE;
    
    jwifi_mlme_enqueue(sc->mlme, SYNC_STATE_MACHINE, MT2_MLME_SCAN_REQ,
	sizeof(jrt_mlme_scan_req_t), &scan_req);
    
    jwifi_mlme_stm_set_state(sc->mlme, MLME_CNTL_STATE_MACHINE, 
        CNTL_WAIT_OID_LIST_SCAN);
    
    DBG_V(DHOST_WIFI, ("cmd_bss_list_scan: OK\n"));
}

static void cmd_bssid_join(jrt_softc_t *sc, jwifi_mlme_queue_elem_t *elem)
{
    DBG_V(DHOST_WIFI, ("cmd_bssid_join: Enter\n"));

    DBG_V(DHOST_WIFI, ("cmd_bssid_join: OK\n"));
}

static void cmd_ssid_join(jrt_softc_t *sc, jwifi_mlme_queue_elem_t *elem)
{
    jwifi_bss_t bss;
    uint8_t ssid_str[MAX_LEN_OF_SSID + 1];

    DBG_V(DHOST_WIFI, ("cmd_ssid_join: Enter\n"));

    j_memcpy(&bss, elem->msg, sizeof(jwifi_bss_t));

    j_memset(ssid_str, 0, MAX_LEN_OF_SSID + 1);
    j_memcpy(ssid_str, bss.ssid.ssid, bss.ssid.len);

    DBG_I(DHOST_WIFI, ("cmd_bssid_join: SSID: %s\n", ssid_str));

    bss_join(sc, &bss);

    DBG_V(DHOST_WIFI, ("cmd_ssid_join: OK\n"));
}

static void cmd_disassoc(jrt_softc_t *sc, jwifi_mlme_queue_elem_t *elem)
{
    jwifi_mlme_disassoc_req_t req;

    DBG_V(DHOST_WIFI, ("cmd_disassoc: Enter\n"));

    jwifi_mac_copy(req.addr, sc->link.bssid);
    req.reason = REASON_DISASSOC_STA_LEAVING;
    req.timeout = DISASSOC_TIMEOUT;

    jwifi_mlme_enqueue(sc->mlme, ASSOC_STATE_MACHINE, MT2_MLME_DISASSOC_REQ,
	sizeof(jwifi_mlme_disassoc_req_t), &req);

    jwifi_mlme_stm_set_state(sc->mlme, MLME_CNTL_STATE_MACHINE, 
        CNTL_WAIT_DISASSOC);

    DBG_V(DHOST_WIFI, ("cmd_disassoc: OK\n"));
}

static void do_cmd_idle(jrt_softc_t *sc, jwifi_mlme_queue_elem_t *elem) 
{
    DBG_V(DHOST_WIFI, ("do_cmd_idle: Enter\n"));

    switch(elem->msg_type) 
    {
    case OID_802_11_BSSID_LIST_SCAN:
        cmd_bss_list_scan(sc, elem);
        break;
    case OID_802_11_BSSID:
        cmd_bssid_join(sc, elem);
        break;
    case OID_802_11_SSID:
        cmd_ssid_join(sc, elem);
        break;
    case OID_802_11_DISASSOCIATE:
        cmd_disassoc(sc, elem);
        break;
    case OID_802_11_LINK_DOWN:
        link_down(sc);
        break;
    default:
        DBG_E(DHOST_WIFI, ("do_cmd_idle: Illegal message %d\n", 
            elem->msg_type));
        break;
    }

    DBG_V(DHOST_WIFI, ("do_cmd_idle: OK\n"));
}

static void do_cmd_wait_join(jrt_softc_t *sc, jwifi_mlme_queue_elem_t *elem) 
{
    uint16_t status;
    jwifi_mlme_auth_req_t req;

    DBG_V(DHOST_WIFI, ("do_cmd_wait_join: Enter\n"));

    if (elem->msg_type != MT2_JOIN_CONF)
    {
	DBG_E(DHOST_WIFI, ("do_cmd_wait_join: Exiting with error\n"));
	return;
    }

    j_memcpy(&status, elem->msg, sizeof(uint16_t));

    if (status != MLME_SUCCESS)
    {
	DBG_E(DHOST_WIFI, ("do_cmd_wait_join: Exiting with error\n"));
	return;
    }

    jwifi_mac_copy(req.addr, sc->connect.bssid);
    req.timeout = AUTH_TIMEOUT;
    req.alg = sc->connect.alg;

    DBG_I(DHOST_WIFI, ("do_cmd_wait_join: Encryption = %d\n",
	sc->connect.bss.auth_mode));

    jwifi_mlme_enqueue(sc->mlme, AUTH_STATE_MACHINE, MT2_MLME_AUTH_REQ, 
	sizeof(jwifi_mlme_auth_req_t), &req);    

    jwifi_mlme_stm_set_state(sc->mlme, MLME_CNTL_STATE_MACHINE, CNTL_WAIT_AUTH);

    DBG_V(DHOST_WIFI, ("do_cmd_wait_join: OK\n"));
}

static void do_cmd_wait_auth(jrt_softc_t *sc, jwifi_mlme_queue_elem_t *elem) 
{
    uint16_t status;
    jwifi_mlme_assoc_req_t req;

    DBG_V(DHOST_WIFI, ("do_cmd_wait_auth: Enter\n"));

    if (elem->msg_type != MT2_AUTH_CONF)
    {
	DBG_E(DHOST_WIFI, ("do_cmd_wait_auth: Exiting with error\n"));
	return;
    }

    j_memcpy(&status, elem->msg, sizeof(uint16_t));

    if (status != MLME_SUCCESS)
    {
	if ((sc->sec_ctx.auth_mode == JWIFI_AUTH_MODE_SHARED) &&
	    (sc->connect.alg == JWIFI_AUTH_MODE_SHARED))
	{
	    jwifi_mlme_auth_req_t req;
	    jwifi_wep_t *wep = (jwifi_wep_t *)sc->wep;

	    jwifi_wep_stop(wep);

	    sc->connect.alg = JWIFI_AUTH_MODE_OPEN;

            sc->sec_ctx.pair_cipher = sc->connect.bss.cipher.pair;
            sc->sec_ctx.group_cipher = sc->connect.bss.cipher.group;
            sc->sec_ctx.auth_mode = sc->connect.bss.auth_mode; 

            jwifi_mac_copy(req.addr, sc->connect.bssid);
            req.timeout = AUTH_TIMEOUT;
            req.alg = sc->connect.alg;

            jwifi_mlme_enqueue(sc->mlme, AUTH_STATE_MACHINE, MT2_MLME_AUTH_REQ,
	        sizeof(jwifi_mlme_auth_req_t), &req);    

            jwifi_mlme_stm_set_state(sc->mlme, MLME_CNTL_STATE_MACHINE,
		CNTL_WAIT_AUTH);

	    DBG_W(DHOST_WIFI, ("do_cmd_wait_auth: Failed Shared, trying "
		"Open\n"));

	    return;
	}
	
	DBG_E(DHOST_WIFI, ("do_cmd_wait_auth: Exiting with error\n"));
	return;
    }

    jwifi_mac_copy(req.addr, sc->connect.bssid);
    req.capability_info = sc->connect.capability_info;
    req.timeout = ASSOC_TIMEOUT;
    req.listen_intv = sc->ad.port_cfg.default_listen_count;
    
    jwifi_mlme_enqueue(sc->mlme, ASSOC_STATE_MACHINE, MT2_MLME_ASSOC_REQ, 
	sizeof(jwifi_mlme_assoc_req_t), &req);    

    jwifi_mlme_stm_set_state(sc->mlme, MLME_CNTL_STATE_MACHINE, 
        CNTL_WAIT_ASSOC);

    DBG_V(DHOST_WIFI, ("do_cmd_wait_auth: OK\n"));
}

static void do_cmd_wait_assoc(jrt_softc_t *sc, jwifi_mlme_queue_elem_t *elem) 
{
    uint16_t status;

    DBG_V(DHOST_WIFI, ("do_cmd_wait_assoc: Enter\n"));

    if (elem->msg_type != MT2_ASSOC_CONF)
    {
	DBG_E(DHOST_WIFI, ("do_cmd_wait_assoc: Exiting with error\n"));
	return;
    }

    j_memcpy(&status, elem->msg, sizeof(uint16_t));

    if (status != MLME_SUCCESS)
    {
	DBG_E(DHOST_WIFI, ("do_cmd_wait_assoc: Exiting with error\n"));
        jwifi_mlme_stm_set_state(sc->mlme, MLME_CNTL_STATE_MACHINE, CNTL_IDLE);
	return;
    }

    link_up(sc);

    jwifi_mlme_stm_set_state(sc->mlme, MLME_CNTL_STATE_MACHINE, CNTL_IDLE);

    DBG_V(DHOST_WIFI, ("do_cmd_wait_assoc: OK\n"));
}

static void do_cmd_wait_disassoc(jrt_softc_t *sc, jwifi_mlme_queue_elem_t *elem)
{
    DBG_V(DHOST_WIFI, ("do_cmd_wait_disassoc: Enter\n"));

    if (elem->msg_type != MT2_DISASSOC_CONF)
    {
	DBG_E(DHOST_WIFI, ("do_cmd_wait_disassoc: Exiting with error\n"));
	return;
    }

    link_down(sc);

    jwifi_mlme_stm_set_state(sc->mlme, MLME_CNTL_STATE_MACHINE, CNTL_IDLE);

    DBG_V(DHOST_WIFI, ("do_cmd_wait_disassoc: OK\n"));
}

result_t jwifi_mlme_cntl_init(jrt_softc_t *sc, void **stm_handler)
{
    result_t rc = UWE_OK;
    local_stm_t *stm;
    
    DBG_V(DHOST_WIFI, ("jwifi_mlme_cntl_init: Enter\n"));

    *stm_handler = NULL;
    
    stm = (local_stm_t *)jmalloc(sizeof(local_stm_t), M_ZERO);
    if (!stm)
    {
	rc = UWE_NOMEM;
	goto Error;
    }

    rc = jwifi_stm_init(0, 0, CNTL_IDLE, NULL, (void *)stm, (void **)&stm->stm);
    if (rc)
	goto Error;

    stm->sc = (void *)sc;

    *stm_handler = (void *)stm;

    DBG_V(DHOST_WIFI, ("jwifi_mlme_cntl_init: OK\n"));

    return UWE_OK;

Error:
    
    DBG_E(DHOST_WIFI, ("jwifi_mlme_cntl_init: Error - %d\n", rc));

    return rc;
}

void jwifi_mlme_cntl_uninit(void *stm_handler)
{
    local_stm_t *stm = (local_stm_t *)stm_handler;
    
    DBG_V(DHOST_WIFI, ("jwifi_mlme_cntl_uninit: Enter\n"));

    if (!stm)
	return;

    jwifi_mlme_cntl_reset((void *)stm);

    if (stm->stm)
    {
	jwifi_stm_uninit(stm->stm);
	stm->stm = NULL;
    }

    jfree(stm);

    DBG_V(DHOST_WIFI, ("jwifi_mlme_cntl_uninit: OK\n"));
}

void *jwifi_mlme_cntl_get_stm(void *stm_handler)
{
    local_stm_t *stm = (local_stm_t *)stm_handler;
    
    return stm->stm;
}

void jwifi_mlme_cntl_reset(void *stm_handler)
{
    local_stm_t *stm = (local_stm_t *)stm_handler;
    
    jwifi_stm_reset(stm->stm);
}

void jwifi_mlme_cntl_do_cmd(jrt_softc_t *sc, jwifi_mlme_queue_elem_t *elem) 
{
    uint32_t state;

    DBG_V(DHOST_WIFI, ("jwifi_mlme_cntl_do_cmd: Enter\n"));

    state = jwifi_mlme_stm_get_state(sc->mlme, MLME_CNTL_STATE_MACHINE);
    
    switch (state) 
    {
    case CNTL_IDLE:
        do_cmd_idle(sc, elem);
        break;
    case CNTL_WAIT_OID_LIST_SCAN:
        if (elem->msg_type == MT2_SCAN_CONF) 
        {
	    result_t status = UWE_OK;
	    
            sc->scanning = 0;

            jwifi_mlme_stm_set_state(sc->mlme, MLME_CNTL_STATE_MACHINE, 
                CNTL_IDLE);

	    jwifi_mlme_enqueue(sc->mlme, IF_STATE_MACHINE,
		STM_IF_MSG_SCAN_FINISH, sizeof(result_t), &status);

            DBG_I(DHOST_WIFI, ("jwifi_mlme_cntl_do_cmd: SCAN FINISHED !!!\n"));
        }
        break;
    case CNTL_WAIT_JOIN:
        do_cmd_wait_join(sc, elem);
        break;
    case CNTL_WAIT_AUTH:
        do_cmd_wait_auth(sc, elem);
        break;
    case CNTL_WAIT_ASSOC:
        do_cmd_wait_assoc(sc, elem);
        break;
    case CNTL_WAIT_DISASSOC:
        do_cmd_wait_disassoc(sc, elem);
        break;
    default:
        DBG_E(DHOST_WIFI, ("jwifi_mlme_cntl_do_cmd: !ERROR! CNTL - Illegal "
            "message type(=%d)", elem->msg_type));
        break;
    }

    DBG_V(DHOST_WIFI, ("jwifi_mlme_cntl_do_cmd: OK\n"));
}

