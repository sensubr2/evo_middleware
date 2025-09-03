/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _JWIFI_WEP_H_INCLUDED_
#define _JWIFI_WEP_H_INCLUDED_

typedef struct jwifi_wep_s {
    jrt_softc_t			*sc;

    uint32_t			shift_reg;

    uint32_t			fcs_crc_32;

    uint8_t			key[13];
    uint8_t			key_len;
    uint8_t			key_idx;

    jwifi_security_context_t	*sec_ctx;

    jwifi_arcfour_t		af_ctx;
} jwifi_wep_t;

result_t jwifi_wep_init(jwifi_wep_t *wep, jrt_softc_t *sc);
void jwifi_wep_uninit(jwifi_wep_t *wep);

void jwifi_wep_start(jwifi_wep_t *wep, uint8_t *out);
void jwifi_wep_stop(jwifi_wep_t *wep);

void jwifi_wep_encrypt(jwifi_wep_t *wep, uint8_t *src, uint8_t *dest, 
    uint32_t len);

void jwifi_wep_set_icv(jwifi_wep_t *wep, uint8_t *dest);

result_t jwifi_wep_set_key(jwifi_wep_t *wep, uint8_t key_idx, uint8_t *key, 
    uint8_t key_len);

uint8_t jwifi_wep_random_byte(jwifi_wep_t *wep);

#endif

