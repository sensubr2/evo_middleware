/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _JWIFI_ARCFOUR_H_INCLUDED_
#define _JWIFI_ARCFOUR_H_INCLUDED_

typedef struct jwifi_arcfour_s {
    uint_t	x;
    uint_t	y;
    uint8_t	state[256];
} jwifi_arcfour_t;

void jwifi_arcfour_init(jwifi_arcfour_t *ctx, uint8_t *key, uint_t key_len);

uint8_t jwifi_arcfour_byte(jwifi_arcfour_t *ctx);

void jwifi_arcfour_decrypt(jwifi_arcfour_t *ctx, uint8_t *dest, uint8_t *src,
    uint_t len);

void jwifi_arcfour_encrypt(jwifi_arcfour_t *ctx, uint8_t *dest, uint8_t *src,
    uint_t len);
    
#endif
