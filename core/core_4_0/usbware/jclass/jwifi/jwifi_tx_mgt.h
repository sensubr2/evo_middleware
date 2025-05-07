/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _JWIFI_TX_MGT_H_INCLUDED_
#define _JWIFI_TX_MGT_H_INCLUDED_

void jwifi_tx_mgt_send(jrt_softc_t *sc, void *buff, uint32_t len);

void jwifi_tx_mgt_mac_header_init(jrt_softc_t *sc, uint8_t sub_type, 
    uint8_t to_ds, uint8_t *da, uint8_t *bssid, jwifi_header_802_11_t *hdr);

void jwifi_tx_mgt_make_frame(uint8_t *buffer, uint32_t *offset, void *param, 
    uint32_t param_len);

#endif

