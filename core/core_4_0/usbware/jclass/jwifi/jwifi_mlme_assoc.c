/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>

#include "jrt.h"
#include "jwifi_utils.h"
#include "jwifi_stm.h"
#include "jwifi_wpa.h"
#include "jwifi_tx_mgt.h"
#include "jrt_mlme.h"
#include "jwifi_mlme_cntl.h"
#include "jwifi_mlme_assoc.h"

typedef struct local_stm {
    void	*stm;
    jrt_softc_t	*sc;
    jtask_h	assoc_timer;
    jtask_h	disassoc_timer;
} local_stm_t;

static void assoc_timeout(void *data)
{
    jrt_softc_t *sc = (jrt_softc_t *)data;
    
    DBG_V(DHOST_WIFI, ("assoc_timeout: Enter\n"));
    
    if ((!sc->dev_attached) || (!sc->dev_up))
	return;

    jwifi_mlme_enqueue(sc->mlme, ASSOC_STATE_MACHINE, MT2_ASSOC_TIMEOUT, 0, 
        NULL);
    
    DBG_V(DHOST_WIFI, ("assoc_timeout: OK\n"));
}

static void disassoc_timeout(void *data)
{
    jrt_softc_t *sc = (jrt_softc_t *)data;
    
    DBG_V(DHOST_WIFI, ("disassoc_timeout: Enter\n"));
    
    if ((!sc->dev_attached) || (!sc->dev_up))
	return;

    jwifi_mlme_enqueue(sc->mlme, ASSOC_STATE_MACHINE, MT2_DISASSOC_TIMEOUT, 0, 
        NULL);
    
    DBG_V(DHOST_WIFI, ("disassoc_timeout: OK\n"));
}

static bool_t disassoc_common_action(jrt_softc_t *sc, local_stm_t *stm, 
    void *data, uint16_t *status)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    jwifi_frame_802_11_t *frame = (jwifi_frame_802_11_t *)elem->msg;
    uint8_t *octet = (uint8_t *)frame->octet;
    
    DBG_V(DHOST_WIFI, ("disassoc_common_action: Enter\n"));

    if (!jwifi_mac_equal(sc->connect.bssid, (uint8_t *)frame->hdr.addr2))
    {
	DBG_E(DHOST_WIFI, ("disassoc_common_action: Wrong mac.\n"));
	return 0;
    }

    j_memcpy(status, (void *)&octet[2], sizeof(uint16_t));
    
    DBG_V(DHOST_WIFI, ("disassoc_common_action: Received response to me "
        "status = %d\n", *status));
    
    jtask_stop(stm->disassoc_timer);

    jwifi_stm_set_state(stm->stm, ASSOC_IDLE);

    DBG_V(DHOST_WIFI, ("disassoc_common_action: OK\n"));

    return 1;
}

static void assoc_req_action(void *stm_h, void *data)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    uint16_t status;
    jwifi_mlme_assoc_req_t req;
    uint8_t *out_buff;
    jwifi_header_802_11_t hdr;
    uint32_t frame_len = 0;
    uint8_t ssid_ie = IE_SSID;
    uint8_t sup_rate_ie = IE_SUPP_RATES;
    uint8_t ext_rate_ie = IE_EXT_SUPP_RATES;

    DBG_V(DHOST_WIFI, ("assoc_req_action: Enter\n"));

    j_memcpy(&req, elem->msg, sizeof(jwifi_mlme_assoc_req_t));

    jtask_stop(stm->assoc_timer);
    
    jwifi_mac_copy(sc->connect.bssid, req.addr);

    out_buff = (uint8_t *)jmalloc(MAX_LEN_OF_MLME_BUFFER, M_ZERO);
    if (!out_buff)
    {
	DBG_E(DHOST_WIFI, ("assoc_req_action: Allocate memory failed\n"));

	status = MLME_FAIL_NO_RESOURCE;
	jwifi_stm_set_state(stm->stm, ASSOC_IDLE);
	
	jwifi_mlme_enqueue(sc->mlme, MLME_CNTL_STATE_MACHINE, MT2_ASSOC_CONF,
            2, &status);

	return;
    }
    
    DBG_I(DHOST_WIFI, ("assoc_req_action: Sending assoc request...'%32s'\n",
        sc->connect.ssid.ssid));

    jwifi_tx_mgt_mac_header_init(sc, SUBTYPE_ASSOC_REQ, 0, req.addr, 
        sc->connect.bssid, &hdr);

    jwifi_tx_mgt_make_frame(out_buff, &frame_len, &hdr, 
        sizeof(jwifi_header_802_11_t));
    jwifi_tx_mgt_make_frame(out_buff, &frame_len, &req.capability_info, 2);
    jwifi_tx_mgt_make_frame(out_buff, &frame_len, &req.listen_intv, 2);
    jwifi_tx_mgt_make_frame(out_buff, &frame_len, &ssid_ie, 1);
    jwifi_tx_mgt_make_frame(out_buff, &frame_len, &sc->connect.ssid.len, 1);
    jwifi_tx_mgt_make_frame(out_buff, &frame_len, sc->connect.ssid.ssid, 
        sc->connect.ssid.len);
    jwifi_tx_mgt_make_frame(out_buff, &frame_len, &sup_rate_ie, 1);
    jwifi_tx_mgt_make_frame(out_buff, &frame_len, &sc->connect.sup_rate_len, 1);
    jwifi_tx_mgt_make_frame(out_buff, &frame_len, sc->connect.sup_rate, 
        sc->connect.sup_rate_len);

    if (sc->connect.ext_rate_len)
    {
	jwifi_tx_mgt_make_frame(out_buff, &frame_len, &ext_rate_ie, 1);
	jwifi_tx_mgt_make_frame(out_buff, &frame_len, &sc->connect.ext_rate_len,
            1);
	jwifi_tx_mgt_make_frame(out_buff, &frame_len, sc->connect.ext_rate, 
            sc->connect.ext_rate_len);
    }

    if ((sc->connect.bss.auth_mode == JWIFI_AUTH_MODE_WPA_PSK) ||
	(sc->connect.bss.auth_mode == JWIFI_AUTH_MODE_WPA2_PSK))
    {
	jwifi_wpa_t *wpa = (jwifi_wpa_t *)sc->wpa;

	DBG_I(DHOST_WIFI, ("assoc_req_action: WPA add %d\n", wpa->rsn_ie_len));

	jwifi_tx_mgt_make_frame(out_buff, &frame_len, wpa->rsn_ie, 
            wpa->rsn_ie_len);
    }
   
    jwifi_tx_mgt_send(sc, out_buff, frame_len);

    status = MLME_SUCCESS;
    jwifi_stm_set_state(stm->stm, ASSOC_WAIT_RSP);

    jtask_schedule(stm->assoc_timer, req.timeout, assoc_timeout, (void *)sc);
    
    DBG_V(DHOST_WIFI, ("assoc_req_action: OK\n"));
}

static void disassoc_req_action(void *stm_h, void *data)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    uint16_t status;
    jwifi_mlme_disassoc_req_t req;
    uint8_t *out_buff;
    jwifi_header_802_11_t hdr;
    uint32_t frame_len = 0;

    DBG_V(DHOST_WIFI, ("disassoc_req_action: Enter\n"));

    j_memcpy(&req, elem->msg, sizeof(jwifi_mlme_assoc_req_t));

    jtask_stop(stm->disassoc_timer);
   
    out_buff = (uint8_t *)jmalloc(MAX_LEN_OF_MLME_BUFFER, M_ZERO);
    if (!out_buff)
    {
	DBG_E(DHOST_WIFI, ("disassoc_req_action: Allocate memory failed\n"));

	status = MLME_FAIL_NO_RESOURCE;
	jwifi_stm_set_state(stm->stm, ASSOC_IDLE);
	
	jwifi_mlme_enqueue(sc->mlme, MLME_CNTL_STATE_MACHINE, 
            MT2_DISASSOC_CONF, 2, &status);

	return;
    }

    DBG_I(DHOST_WIFI, ("disassoc_req_action: Sending disassoc request...\n"));

    jwifi_tx_mgt_mac_header_init(sc, SUBTYPE_DISASSOC, 0, req.addr, req.addr,
        &hdr);

    jwifi_tx_mgt_make_frame(out_buff, &frame_len, &hdr, 
        sizeof(jwifi_header_802_11_t));
    jwifi_tx_mgt_make_frame(out_buff, &frame_len, &req.reason, 2);

    jwifi_tx_mgt_send(sc, out_buff, frame_len);

    status = MLME_SUCCESS;
    jwifi_stm_set_state(stm->stm, DISASSOC_WAIT_RSP);

    jtask_schedule(stm->disassoc_timer, req.timeout, disassoc_timeout, 
        (void *)sc);
    
    DBG_V(DHOST_WIFI, ("disassoc_req_action: OK\n"));
}

static void disassoc_peer_action(void *stm_h, void *data)
{
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    uint16_t status;
    
    DBG_V(DHOST_WIFI, ("disassoc_peer_action: Enter\n"));

    if (!disassoc_common_action(sc, stm, data, &status))
	return;

    jwifi_mlme_reset(sc->mlme);

    jwifi_mlme_enqueue(sc->mlme, MLME_CNTL_STATE_MACHINE, OID_802_11_LINK_DOWN,
        2, &status);
    
    DBG_V(DHOST_WIFI, ("disassoc_peer_action: OK\n"));
}

static void assoc_rsp_action(void *stm_h, void *data)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    jwifi_frame_802_11_t *frame = (jwifi_frame_802_11_t *)elem->msg;
    uint16_t status;
    uint8_t  addr2[MAC_ADDR_LEN];
    uint8_t *octet = (uint8_t *)frame->octet;
    
    DBG_V(DHOST_WIFI, ("assoc_rsp_action: Enter\n"));

    jwifi_mac_copy(addr2, (uint8_t *)frame->hdr.addr2);

    if (!jwifi_mac_equal(sc->connect.bssid, addr2))
    {
	DBG_E(DHOST_WIFI, ("assoc_rsp_action: Wrong mac.\n"));
	return;
    }

    j_memcpy(&status, (void *)&octet[2], sizeof(uint16_t));

    DBG_I(DHOST_WIFI, ("assoc_rsp_action: Received response to me "
        "status = %d\n", status));

    if (status != MLME_SUCCESS)
    {
	jwifi_stm_set_state(stm->stm, ASSOC_IDLE);

	jwifi_mlme_enqueue(sc->mlme, MLME_CNTL_STATE_MACHINE, MT2_ASSOC_CONF, 2,
            &status);

	DBG_E(DHOST_WIFI, ("assoc_rsp_action: Assotiation failed with "
            "status %d\n", status));
	
	return;
    }

    jtask_stop(stm->assoc_timer);
    
    sc->connected = 1;

    sc->connect.bss_type = BSS_INFRA;
    
    jwifi_mac_copy(sc->connect.bssid, addr2);
    
    j_memcpy(&sc->connect.aid, (void *)&octet[4], 2);
    sc->connect.aid &= 0x3fff;

    j_memcpy(&sc->connect.capability_info, (void *)&frame->octet[0], 2);

    sc->connect.sup_rate_len = octet[7];
    j_memcpy(sc->connect.sup_rate, (void *)&octet[8], sc->connect.sup_rate_len);
   
    sc->connect.sup_rate_len = octet[7];
    j_memcpy(sc->connect.sup_rate, (void *)&octet[8], sc->connect.sup_rate_len);

    jwifi_stm_set_state(stm->stm, ASSOC_IDLE);
    
    jwifi_mlme_enqueue(sc->mlme, MLME_CNTL_STATE_MACHINE, MT2_ASSOC_CONF, 2,
        &status);
    
    DBG_V(DHOST_WIFI, ("assoc_rsp_action: OK\n"));
}

static void assoc_timeout_action(void *stm_h, void *data)
{
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    uint16_t status;
    
    DBG_E(DHOST_WIFI, ("assoc_timeout_action: Enter\n"));
    
    jwifi_stm_set_state(stm->stm, ASSOC_IDLE);

    status = MLME_REJ_TIMEOUT;

    jwifi_mlme_enqueue(sc->mlme, MLME_CNTL_STATE_MACHINE, MT2_ASSOC_CONF, 2, 
        &status);
    
    DBG_E(DHOST_WIFI, ("assoc_timeout_action: OK\n"));
}

static void disassoc_rsp_action(void *stm_h, void *data)
{
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    uint16_t status;
    
    DBG_V(DHOST_WIFI, ("disassoc_rsp_action: Enter\n"));

    if (!disassoc_common_action(sc, stm, data, &status))
	return;

    jwifi_mlme_enqueue(sc->mlme, MLME_CNTL_STATE_MACHINE, MT2_DISASSOC_CONF, 2,
        &status);
    
    DBG_V(DHOST_WIFI, ("disassoc_rsp_action: OK\n"));
}

static void disassoc_timeout_action(void *stm_h, void *data)
{
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    uint16_t status;
    
    DBG_V(DHOST_WIFI, ("disassoc_timeout_action: Enter\n"));
    
    jwifi_stm_set_state(stm->stm, ASSOC_IDLE);

    status = MLME_SUCCESS;

    jwifi_mlme_enqueue(sc->mlme, MLME_CNTL_STATE_MACHINE, MT2_DISASSOC_CONF, 2,
        &status);
    
    DBG_V(DHOST_WIFI, ("disassoc_timeout_action: OK\n"));
}

static void assoc_default_func(void *stm_h, void *data)
{
    DBG_W(DHOST_WIFI, ("assoc_default_func: Enter\n"));
    DBG_W(DHOST_WIFI, ("assoc_default_func: OK\n"));
}

result_t jwifi_mlme_assoc_init(jrt_softc_t *sc, void **stm_handler)
{
    result_t rc = UWE_OK;
    local_stm_t *stm;
    
    DBG_V(DHOST_WIFI, ("jwifi_mlme_assoc_init: Enter\n"));

    *stm_handler = NULL;
    
    stm = (local_stm_t *)jmalloc(sizeof(local_stm_t), M_ZERO);
    if (!stm)
    {
	rc = UWE_NOMEM;
	goto Error;
    }

    rc = jwifi_stm_init(MAX_ASSOC_STATE, MAX_ASSOC_MSG, ASSOC_IDLE,
	assoc_default_func, (void *)stm, (void **)&stm->stm);
    if (rc)
	goto Error;

    /* Column 1 */
    jwifi_stm_set_action(stm->stm, ASSOC_IDLE, MT2_MLME_ASSOC_REQ,
        assoc_req_action);
    jwifi_stm_set_action(stm->stm, ASSOC_IDLE, MT2_MLME_DISASSOC_REQ,
	disassoc_req_action);
    jwifi_stm_set_action(stm->stm, ASSOC_IDLE, MT2_PEER_DISASSOC_REQ,
	disassoc_peer_action);

    /* Column 2 */
    jwifi_stm_set_action(stm->stm, ASSOC_WAIT_RSP, MT2_PEER_ASSOC_RSP,
	assoc_rsp_action);
    jwifi_stm_set_action(stm->stm, ASSOC_WAIT_RSP, MT2_ASSOC_TIMEOUT,
	assoc_timeout_action);

    /* Column 3 */
    jwifi_stm_set_action(stm->stm, DISASSOC_WAIT_RSP, MT2_PEER_DISASSOC_REQ,
	disassoc_rsp_action);
    jwifi_stm_set_action(stm->stm, DISASSOC_WAIT_RSP, MT2_DISASSOC_TIMEOUT,
	disassoc_timeout_action);

    /* Timers */
    jtask_init(&stm->assoc_timer, TASK_CLASS_DRIVER);
    jtask_init(&stm->disassoc_timer, TASK_CLASS_DRIVER);

    stm->sc = (void *)sc;

    *stm_handler = (void *)stm;
    
    DBG_V(DHOST_WIFI, ("jwifi_mlme_assoc_init: OK\n"));

    return UWE_OK;

Error:
    
    DBG_E(DHOST_WIFI, ("jwifi_mlme_assoc_init: Error - %d\n", rc));

    return rc;
}

void jwifi_mlme_assoc_uninit(void *stm_handler)
{
    local_stm_t *stm = (local_stm_t *)stm_handler;
    
    DBG_V(DHOST_WIFI, ("jwifi_mlme_assoc_uninit: Enter\n"));

    if (!stm)
	return;

    jwifi_mlme_assoc_reset((void *)stm);

    if (stm->assoc_timer)
    {
	jtask_uninit(stm->assoc_timer);
	stm->assoc_timer = NULL;
    }

    if (stm->disassoc_timer)
    {
	jtask_uninit(stm->disassoc_timer);
	stm->disassoc_timer = NULL;
    }

    if (stm->stm)
    {
	jwifi_stm_uninit(stm->stm);
	stm->stm = NULL;
    }

    jfree(stm);

    DBG_V(DHOST_WIFI, ("jwifi_mlme_assoc_uninit: OK\n"));
}

void *jwifi_mlme_assoc_get_stm(void *stm_handler)
{
    local_stm_t *stm = (local_stm_t *)stm_handler;
    
    return stm->stm;
}

void jwifi_mlme_assoc_reset(void *stm_handler)
{
    local_stm_t *stm = (local_stm_t *)stm_handler;
    
    jtask_stop(stm->assoc_timer);
    jtask_stop(stm->disassoc_timer);

    jwifi_stm_reset(stm->stm);
}

