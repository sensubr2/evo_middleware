/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _JRT_REG_ACCESS_H_INCLUDED_
#define _JRT_REG_ACCESS_H_INCLUDED_

result_t jrt_read_bbp_register(jrt_softc_t *sc, uint8_t reg, uint8_t *value);
result_t jrt_write_bbp_register(jrt_softc_t *sc, uint8_t reg, uint8_t value);

result_t jrt_write_rf_register(jrt_softc_t *sc, uint32_t value);

#endif

