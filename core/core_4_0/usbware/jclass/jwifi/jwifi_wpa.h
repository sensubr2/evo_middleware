/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _JWIFI_WPA_H_INCLUDED_
#define _JWIFI_WPA_H_INCLUDED_

#include "jwifi_arcfour.h"

typedef enum eap_type_e {
    EAP_TYPE_PACKET = 0,
    EAP_TYPE_START,
    EAP_TYPE_LOGOFF,
    EAP_TYPE_KEY,
    EAP_TYPE_ASF_ALERT,
    EAP_TYPE_MAX
} eap_type_t;

typedef struct jwifi_wpa_s {
    jrt_softc_t			*sc;

    uint8_t			key[128];
    uint8_t			key_len;

    jwifi_encryption_t		encryption_type;

    uint8_t			replay_counter[8];
    uint8_t			a_nonce[32];
    uint8_t			s_nonce[32];

    jwifi_cipher_key_t		psk_key;
    uint8_t			ptk[64];

    uint8_t			rsn_ie[44];
    uint8_t			rsn_ie_len;

    jwifi_arcfour_t		af_ctx;

    jwifi_security_context_t	*sec_ctx;
} jwifi_wpa_t;

result_t jwifi_wpa_init(jwifi_wpa_t *wpa, jrt_softc_t *sc);
void jwifi_wpa_uninit(jwifi_wpa_t *wpa);

result_t jwifi_wpa_set_key(jwifi_wpa_t *wpa, uint8_t *key, uint8_t key_len);

#endif

