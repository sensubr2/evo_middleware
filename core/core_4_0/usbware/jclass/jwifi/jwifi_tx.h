/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _JWIFI_TX_H_INCLUDED_
#define _JWIFI_TX_H_INCLUDED_

uint16_t jwifi_tx_calc_duration(jrt_softc_t *sc, uint8_t rate, uint32_t size);

void jwifi_tx_write_descriptor(jrt_softc_t *sc, jwifi_txd_t *source_txd, 
    uint8_t cipher_alg, uint8_t key_table, uint8_t key_idx, bool_t ack, 
    bool_t fragment, bool_t ins_timestamp, uint8_t retry_mode, uint8_t ifs, 
    uint32_t rate, uint32_t length, uint8_t pid, bool_t after_rts_cts);

void jwifi_tx_txd_h2le(jwifi_txd_t *txd);
void jwifi_tx_header_802_11_h2le(jwifi_header_802_11_t *hdr);

#endif

