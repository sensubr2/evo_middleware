/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _JWIFI_AES_H_INCLUDED_
#define _JWIFI_AES_H_INCLUDED_

typedef struct jwifi_aes_context_s {
    uint32_t	erk[64];	/* encryption round keys */
    uint32_t	drk[64];	/* decryption round keys */
    int_t	nr;		/* number of rounds      */
} jwifi_aes_context_t;

void jwifi_aes_set_key(jwifi_aes_context_t *ctx, uint8_t *key, int_t nbits);

void jwifi_aes_decrypt(jwifi_aes_context_t *ctx, uint8_t input[16], 
    uint8_t output[16]);

#endif
