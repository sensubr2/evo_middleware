/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _JRT_RX_H_INCLUDED_
#define _JRT_RX_H_INCLUDED_

result_t jwifi_rx_init(jrt_softc_t *sc);
void jwifi_rx_uninit(jrt_softc_t *sc);
void jrt_rx(jrt_softc_t *sc);

#endif
