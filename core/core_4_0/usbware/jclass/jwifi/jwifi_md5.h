/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#ifndef _JWIFI_MD5_H_INCLUDED_
#define _JWIFI_MD5_H_INCLUDED_

void hmac_sha1(uint8_t *text, int_t text_len, uint8_t *key, int_t key_len,
    unsigned char *digest);

void hmac_md5(uint8_t *key, uint32_t key_len, uint8_t *data, uint32_t data_len,
    uint8_t *mac);

void prf(uint8_t *key, int_t key_len, uint8_t *prefix, int_t prefix_len, 
    uint8_t *data, int_t data_len, uint8_t *output, int_t len);

#endif
