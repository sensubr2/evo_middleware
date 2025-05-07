/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdivar.h>
#include <dev/usb/usbdi_util.h>
#include <dev/usb/usb_quirks.h>

#include "jrt.h"
#include "jwifi_utils.h"
#include "jrt_usb.h"
#include "jrt_mlme.h"
#include "jwifi_tx.h"
#include "jwifi_tx_mgt.h"

#define PID_MGMT_FRAME	0x82

static void tx_cb(jwifi_usb_txrx_context_t *usb_ctx)
{
    jrt_softc_t *sc = (jrt_softc_t *)usb_ctx->sc;

    DBG_V(DHOST_WIFI, ("tx_cb: Enter ctx = %p\n", usb_ctx));

    sc->keep_alive_round = 0;

    jwifi_usb_free_txrx_context(usb_ctx);

    DBG_V(DHOST_WIFI, ("tx_cb: OK\n"));
}

void jwifi_tx_mgt_send(jrt_softc_t *sc, void *buff, uint32_t len)
{
    jwifi_txd_t *txd = NULL;
    uint8_t *dest = NULL;	
    jwifi_header_802_11_t *h80211 = NULL;
    bool_t ack_required;
    uint32_t transfer_buffer_length = 0;
    uint8_t mlme_rate = 0;
    jwifi_tx_buffer_t *transfer_buffer;
    jwifi_usb_txrx_context_t *usb_ctx;
    result_t rc;
    
    DBG_V(DHOST_WIFI, ("jwifi_tx_mgt_send: Enter\n"));

    rc = jwifi_usb_alloc_txrx_context(sc, sizeof(jwifi_tx_buffer_t), &usb_ctx,
	(void **)&transfer_buffer);

    if (rc)
    {
	DBG_E(DHOST_WIFI, ("jwifi_tx_mgt_send: Can not allocate usb "
	    "context\n"));
	return;
    }

    dest = transfer_buffer->tx_buff.wireless_packet;

    txd = (jwifi_txd_t *)(transfer_buffer);

    j_memset(txd, 0, sizeof(jwifi_txd_t));

    h80211 = (jwifi_header_802_11_t *)buff;

    if (h80211->addr1[0] & 0x01)
	mlme_rate = sc->ad.port_cfg.basic_mlme_rate;
    else
	mlme_rate = sc->ad.port_cfg.mlme_rate;
    
    if ((sc->ad.latch_rf_regs.channel > 14) && (mlme_rate < RATE_6))
	mlme_rate = RATE_6;

    DBG_I(DHOST_WIFI, ("jwifi_tx_mgt_send: mlme_rate %d, Channel %d\n",
	mlme_rate, sc->ad.latch_rf_regs.channel));

    __SF16((uint16_t *)&h80211->fc, JWIFI_FRAME_CONTROL_PWR_MGMT, 0);
    
    if (__GF16(h80211->fc, JWIFI_FRAME_CONTROL_TYPE) == BTYPE_CNTL)
    {
	ack_required = 0;
    }
    else
    {
	sc->ad.sequence	= ((sc->ad.sequence) + 1) & (MAX_SEQ_NUMBER);
	__SF16((uint16_t *)&h80211->word0, JWIFI_HEADER_802_11_SEQUENCE, 
            sc->ad.sequence);

	if (h80211->addr1[0] & 0x01)
	{
	    ack_required = 0;
	    h80211->duration = 0;
	}
	else
	{
	    ack_required = 1;
	    h80211->duration = jwifi_tx_calc_duration(sc, mlme_rate, 14);
	}
    }

    jwifi_tx_header_802_11_h2le(h80211);
    j_memcpy(dest, buff, len);

    /* Initialize Priority Descriptor
     * For inter-frame gap, the number is for this frame and next frame
     * For MLME rate, we will fix as 2Mb to match other vendor's implement */

    jwifi_tx_write_descriptor(sc, txd, CIPHER_NONE, 0, 0, ack_required,
	0, 0, SHORT_RETRY, IFS_BACKOFF, mlme_rate, len,	PID_MGMT_FRAME,
	0);

    jwifi_tx_txd_h2le(txd);

    transfer_buffer_length = sizeof(jwifi_txd_t) + len;
    
    if ((transfer_buffer_length % 2) == 1)
	transfer_buffer_length ++;

    usb_ctx->size = transfer_buffer_length;
    usb_ctx->priv = NULL;
    usb_ctx->cb = &tx_cb;

    jwifi_usb_bulk_send(usb_ctx);

    jfree(buff);

    DBG_V(DHOST_WIFI, ("jwifi_tx_mgt_send: OK\n"));
}

void jwifi_tx_mgt_mac_header_init(jrt_softc_t *sc, uint8_t sub_type, 
    uint8_t to_ds, uint8_t *da, uint8_t *bssid, jwifi_header_802_11_t *hdr)
{
    j_memset(hdr, 0, sizeof(jwifi_header_802_11_t));

    __SF16((uint16_t *)&hdr->fc, JWIFI_FRAME_CONTROL_TYPE, BTYPE_MGMT);
    __SF16((uint16_t *)&hdr->fc, JWIFI_FRAME_CONTROL_SUB_TYPE, sub_type);
    __SF16((uint16_t *)&hdr->fc, JWIFI_FRAME_CONTROL_TO_DS, to_ds);

    jwifi_mac_copy((uint8_t *)hdr->addr1, da);
    jwifi_mac_copy((uint8_t *)hdr->addr2, sc->mac_address);
    jwifi_mac_copy((uint8_t *)hdr->addr3, bssid);
}

void jwifi_tx_mgt_make_frame(uint8_t *buffer, uint32_t *offset, void *param, 
    uint32_t param_len) 
{
    j_memcpy(&buffer[*offset], param, param_len);
    *offset += param_len;
}

