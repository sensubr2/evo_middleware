/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdivar.h>
#include <dev/usb/usbdi_util.h>
#include <dev/usb/usb_quirks.h>

#include "jrt.h"
#include "jwifi_utils.h"
#include "jwifi_stm.h"
#include "jrt_reg_access.h"
#include "jrt_adapter.h"
#include "jwifi_tx.h"
#include "jwifi_tx_mgt.h"
#include "jrt_mlme.h"
#include "jwifi_mlme_cntl.h"
#include "jwifi_mlme_if.h"
#include "jwifi_mlme_auth.h"
#include "jwifi_arcfour.h"
#include "jwifi_wep.h"

typedef struct local_stm {
    void	*stm;
    jrt_softc_t	*sc;
    jtask_h	auth_timer;
} local_stm_t;

static void auth_timeout(void *data)
{
    jrt_softc_t *sc = (jrt_softc_t *)data;
    
    DBG_V(DHOST_WIFI, ("auth_timeout: Enter\n"));
    
    if ((!sc->dev_attached) || (!sc->dev_up))
	return;

    DBG_V(DHOST_WIFI, ("auth_timeout: OK\n"));
}

static void auth_req_action(void *stm_h, void *data)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    uint16_t status;
    uint16_t seq;
    jwifi_mlme_auth_req_t req;
    uint8_t *out_buff;
    jwifi_header_802_11_t hdr;
    uint32_t frame_len = 0;

    DBG_V(DHOST_WIFI, ("auth_req_action: Enter\n"));

    j_memcpy(&req, elem->msg, sizeof(jwifi_mlme_auth_req_t));

    jtask_stop(stm->auth_timer);
    
    jwifi_mac_copy(sc->connect.bssid, req.addr);

    out_buff = (uint8_t *)jmalloc(MAX_LEN_OF_MLME_BUFFER, M_ZERO);
    if (!out_buff)
    {
	DBG_E(DHOST_WIFI, ("auth_req_action: Allocate memory failed\n"));

	status = MLME_FAIL_NO_RESOURCE;
	jwifi_stm_set_state(stm->stm, AUTH_REQ_IDLE);
	
	jwifi_mlme_enqueue(sc->mlme, MLME_CNTL_STATE_MACHINE, MT2_AUTH_CONF, 2,
            &status);

	return;
    }

    seq = 1;
    status = MLME_SUCCESS;

    jwifi_tx_mgt_mac_header_init(sc, SUBTYPE_AUTH, 0, req.addr, 
        sc->connect.bssid, &hdr);

    jwifi_tx_mgt_make_frame(out_buff, &frame_len, &hdr, 
        sizeof(jwifi_header_802_11_t));
    jwifi_tx_mgt_make_frame(out_buff, &frame_len, &req.alg, 2);
    jwifi_tx_mgt_make_frame(out_buff, &frame_len, &seq, 2);
    jwifi_tx_mgt_make_frame(out_buff, &frame_len, &status, 2);
   
    jwifi_tx_mgt_send(sc, out_buff, frame_len);

    jwifi_stm_set_state(stm->stm, AUTH_WAIT_SEQ2);

    jtask_schedule(stm->auth_timer, AUTH_TIMEOUT, auth_timeout, (void *)sc);
    
    DBG_V(DHOST_WIFI, ("auth_req_action: OK\n"));
}

static void auth_rsp_action(void *stm_h, void *data)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    jwifi_frame_802_11_t *frame = (jwifi_frame_802_11_t *)elem->msg;
    uint16_t status;
    uint16_t seq;
    uint8_t addr2[MAC_ADDR_LEN];
    uint8_t *octet = (uint8_t *)frame->octet;
    
    DBG_V(DHOST_WIFI, ("auth_rsp_action: Enter\n"));

    jwifi_mac_copy(addr2, (uint8_t *)frame->hdr.addr2);

    if (!jwifi_mac_equal(sc->connect.bssid, addr2))
    {
	DBG_E(DHOST_WIFI, ("auth_rsp_action: Wrong mac.\n"));
	return;
    }

    j_memcpy(&status, (void *)&octet[4], sizeof(uint16_t));

    if (status != MLME_SUCCESS)
    {
	DBG_E(DHOST_WIFI, ("auth_rsp_action: Authentication failed with "
            "status %d\n", status));
	
	goto Exit;
    }

    j_memcpy(&seq, (void *)&octet[2], sizeof(uint16_t));
    
    DBG_I(DHOST_WIFI, ("auth_rsp_action: Received response seq %d to me "
        "status = %d\n", seq, status));

    switch (seq)
    {
    case 2:
        if (jwifi_stm_get_state(stm->stm) != AUTH_WAIT_SEQ2)
        {
            DBG_E(DHOST_WIFI, ("auth_rsp_action: Wrong seq.\n"));

            return;
        }
        break;
    case 4:
        goto Exit;
    default:
        DBG_E(DHOST_WIFI, ("auth_rsp_action: Wrong sequence\n"));
        return;
    }

    switch (sc->connect.alg)
    {
    case JWIFI_AUTH_MODE_SHARED:
	{
	    jwifi_wep_t *wep = (jwifi_wep_t *)sc->wep;
	    uint8_t cipher_chlg_text[CIPHER_TEXT_LEN + 16 + 2];

	    j_memset(cipher_chlg_text, 0, CIPHER_TEXT_LEN + 16 + 2);
	    jwifi_wep_start(wep, cipher_chlg_text);

	    if (sc->connect.alg == JWIFI_AUTH_MODE_SHARED)
	    {
		uint16_t alg;
		uint8_t cipher_text[CIPHER_TEXT_LEN];
		uint16_t rst = MLME_SUCCESS;
		uint8_t *out_buff;
		uint8_t element[2] = { 16, 128 };
		jwifi_header_802_11_t hdr;
		uint32_t frame_len = 0;

		j_memcpy(&alg, (void *)&octet[0], sizeof(uint16_t));

		DBG_I(DHOST_WIFI, ("auth_rsp_action: Encryption alg = %d\n",
		    alg));

		j_memcpy(cipher_text, (uint8_t *)&octet[8], CIPHER_TEXT_LEN);

		seq++;

		out_buff = (uint8_t *)jmalloc(MAX_LEN_OF_MLME_BUFFER, M_ZERO);
		if (!out_buff)
		{
		    DBG_E(DHOST_WIFI, ("auth_rsp_action: Allocate memory "
			"failed\n"));

		    status = MLME_FAIL_NO_RESOURCE;
		    break;
		}

		jwifi_tx_mgt_mac_header_init(sc, SUBTYPE_AUTH, 0, addr2, 
		    sc->connect.bssid, &hdr);

		__SF16((uint16_t *)&hdr.fc, JWIFI_FRAME_CONTROL_WEP, 1);


		alg = uw_htole16(alg);
		seq = uw_htole16(seq);
		rst = uw_htole16(rst);

		jwifi_wep_encrypt(wep, (uint8_t *)&alg, cipher_chlg_text + 4,
		    2);
		jwifi_wep_encrypt(wep, (uint8_t *)&seq, cipher_chlg_text + 6,
		    2);
		jwifi_wep_encrypt(wep, (uint8_t *)&rst, cipher_chlg_text + 8,
		    2);
		jwifi_wep_encrypt(wep, element, cipher_chlg_text + 10, 2);
		jwifi_wep_encrypt(wep, cipher_text, cipher_chlg_text + 12,
		    128);

		jwifi_wep_set_icv(wep, cipher_chlg_text + 140);

		jwifi_tx_mgt_make_frame(out_buff, &frame_len, &hdr, 
		    sizeof(jwifi_header_802_11_t));

		jwifi_tx_mgt_make_frame(out_buff, &frame_len, cipher_chlg_text,
		    CIPHER_TEXT_LEN + 16);

		jwifi_tx_mgt_send(sc, out_buff, frame_len);

		jwifi_stm_set_state(stm->stm, AUTH_WAIT_SEQ4);

		jtask_schedule(stm->auth_timer, AUTH_TIMEOUT, auth_timeout, 
		    (void *)sc);

		DBG_I(DHOST_WIFI, ("auth_rsp_action: OK(SEQ 4)(%d)\n",
		    frame_len));

		return;
	    }

	    break;
	}
    case JWIFI_AUTH_MODE_OPEN:
    case JWIFI_AUTH_MODE_WPA_PSK:
    case JWIFI_AUTH_MODE_WPA2_PSK:
        break;
    default:
        DBG_W(DHOST_WIFI, ("auth_rsp_action: Unsupported authentication "
            "type!\n"));
        return;
    }
   
Exit:

    jtask_stop(stm->auth_timer);

    jwifi_stm_set_state(stm->stm, AUTH_REQ_IDLE);

    jwifi_mlme_enqueue(sc->mlme, MLME_CNTL_STATE_MACHINE, MT2_AUTH_CONF, 2,
        &status);

    DBG_V(DHOST_WIFI, ("auth_rsp_action: OK\n"));
}

static void deauth_action(void *stm_h, void *data)
{
    jwifi_mlme_queue_elem_t *elem = (jwifi_mlme_queue_elem_t *)data;
    local_stm_t *stm = (local_stm_t *)stm_h;
    jrt_softc_t *sc = stm->sc;
    jwifi_frame_802_11_t *frame = (jwifi_frame_802_11_t *)elem->msg;
    uint8_t addr2[MAC_ADDR_LEN];
    
    DBG_V(DHOST_WIFI, ("deauth_action: Enter\n"));

    jwifi_mac_copy(addr2, (uint8_t *)frame->hdr.addr2);

    if (!jwifi_mac_equal(sc->link.bssid, addr2))
    {
	DBG_W(DHOST_WIFI, ("deauth_action: Wrong mac.\n"));
	return;
    }

    jwifi_mlme_reset(sc->mlme);

    jwifi_mlme_enqueue(sc->mlme, IF_STATE_MACHINE, STM_IF_MSG_LINK_DOWN, 0,
	NULL);
    
    jwifi_stm_set_state(stm->stm, AUTH_REQ_IDLE);

    DBG_V(DHOST_WIFI, ("deauth_action: OK\n"));
}

static void auth_default_func(void *stm_h, void *data)
{
}

result_t jwifi_mlme_auth_init(jrt_softc_t *sc, void **stm_handler)
{
    result_t rc = UWE_OK;
    local_stm_t *stm;
    
    DBG_V(DHOST_WIFI, ("jwifi_mlme_auth_init: Enter\n"));

    *stm_handler = NULL;
    
    stm = (local_stm_t *)jmalloc(sizeof(local_stm_t), M_ZERO);
    if (!stm)
    {
	rc = UWE_NOMEM;
	goto Error;
    }
    
    rc = jwifi_stm_init(MAX_AUTH_STATE, MAX_AUTH_MSG, AUTH_REQ_IDLE,
	auth_default_func, (void *)stm, (void **)&stm->stm);
    if (rc)
	goto Error;
    
    /* Column 1 */
    jwifi_stm_set_action(stm->stm, AUTH_REQ_IDLE, MT2_MLME_AUTH_REQ, 
        auth_req_action);
    jwifi_stm_set_action(stm->stm, AUTH_REQ_IDLE, MT2_PEER_DEAUTH, 
        deauth_action);

    /* Column 2 */
    jwifi_stm_set_action(stm->stm, AUTH_WAIT_SEQ2, MT2_PEER_AUTH_EVEN, 
        auth_rsp_action);

    /* Column 4 */
    jwifi_stm_set_action(stm->stm, AUTH_WAIT_SEQ4, MT2_PEER_AUTH_EVEN, 
        auth_rsp_action);

    /* Timers */
    jtask_init(&stm->auth_timer, TASK_CLASS_DRIVER);

    stm->sc = (void *)sc;

    *stm_handler = (void *)stm;
    
    DBG_V(DHOST_WIFI, ("jwifi_mlme_auth_init: OK\n"));

    return UWE_OK;

Error:
    
    DBG_E(DHOST_WIFI, ("jwifi_mlme_auth_init: Error - %d\n", rc));

    return rc;
}

void jwifi_mlme_auth_uninit(void *stm_handler)
{
    local_stm_t *stm = (local_stm_t *)stm_handler;
    
    DBG_V(DHOST_WIFI, ("jwifi_mlme_auth_uninit: Enter\n"));

    if (!stm)
	return;

    jwifi_mlme_auth_reset((void *)stm);

    if (stm->auth_timer)
    {
	jtask_uninit(stm->auth_timer);
	stm->auth_timer = NULL;
    }

    if (stm->stm)
    {
	jwifi_stm_uninit(stm->stm);
	stm->stm = NULL;
    }

    jfree(stm);

    DBG_V(DHOST_WIFI, ("jwifi_mlme_auth_uninit: OK\n"));
}

void *jwifi_mlme_auth_get_stm(void *stm_handler)
{
    local_stm_t *stm = (local_stm_t *)stm_handler;
    
    return stm->stm;
}

void jwifi_mlme_auth_reset(void *stm_handler)
{
    local_stm_t *stm = (local_stm_t *)stm_handler;
    
    jtask_stop(stm->auth_timer);

    jwifi_stm_reset(stm->stm);
}

