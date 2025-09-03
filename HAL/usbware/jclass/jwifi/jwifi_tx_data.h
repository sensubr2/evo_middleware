/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _JWIFI_TX_DATA_H_INCLUDED_
#define _JWIFI_TX_DATA_H_INCLUDED_

void jwifi_tx_data_send(jrt_softc_t *sc, jwifi_packet_t *packet);
void jwifi_tx_data_send_null_frame(jrt_softc_t *sc, uint8_t tx_rate);

#endif

